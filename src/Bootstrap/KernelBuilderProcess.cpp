// KernelBuilderProcess.cpp: the kernel builder makes the singletons that the VM
// needs to start and the first process, starts the VM on the kernel, and then
// compiles the methods that waited for Smalltalk (KernelBuilder.h)
//
// The singletons are made as their initialize methods make them, so those find
// them made. The first process is made as Process>>setLaunchBlock: makes one,
// but its one frame is that of a method, the start-up expression, rather than
// a block. Once the VM has started on it, Smalltalk answers the compiler's
// questions that the kernel builder can't answer itself: the compiler's
// callbacks run on the first process, above its frame, before that frame runs.
// Each message goes through a guard that catches all exceptions, as nothing
// else would handle them yet.

#include "pch.h"
#include "Ist.h"
#include "KernelBuilder.h"
#include "CallIn.h"
#include "CompilerApi.h"
#include "Interpreter.h"
#include "ObjectMemory.h"
#include "StArray.h"
#include "StAssociation.h"
#include "StClassDescription.h"
#include "StHashedCollection.h"
#include "StMethod.h"
#include "StProcess.h"
#include "StString.h"
#include "VirtualMachine.h"

#include <algorithm>

using namespace St;

namespace {
// The instance variables of MemoryManager, in the order of its definition
constexpr size_t LastRequestsIndex = 1;
constexpr size_t HospiceIndex = 2;
constexpr size_t HospiceHighWaterIndex = 3;
constexpr size_t BereavementsIndex = 6;
constexpr size_t BereavedIndex = 7;
constexpr size_t BereavedHighWaterIndex = 8;
constexpr size_t GcIntervalIndex = 9;
constexpr size_t LastGcTimeIndex = 10;
constexpr size_t LastGcDurationIndex = 11;

// The values that MemoryManager>>initialize gives them, and the interval
// between collections that MemoryManager class>>initialize sets
constexpr SmallInteger HospiceHighWater = 64;
constexpr SmallInteger BereavedHighWater = 16;
constexpr SmallInteger GcInterval = 15000;

// The instance variables of Process, in the order of its definition (the
// first is Link's nextLink)
constexpr size_t SuspendedFrameIndex = 1;
constexpr size_t PriorityIndex = 2;
constexpr size_t CallbackDepthIndex = 4;
constexpr size_t FpControlIndex = 7;
constexpr size_t AlreadyPrintedIndex = 11;

// The slots of a stack frame (StackFrame), from its first
constexpr size_t FrameMethodSlot = 0;
constexpr size_t FrameEnvironmentSlot = 1;
constexpr size_t FrameCallerSlot = 2;
constexpr size_t FrameIpSlot = 3;
constexpr size_t FrameSpSlot = 4;
constexpr size_t FrameBpSlot = 5;
constexpr size_t FrameSize = 6;

// The maximum size of the first process's stack, in slots, as Process class>>
// initialize sets it for new processes (DefaultMaxStack)
constexpr size_t MaxStack = 64 * 1024;

// The instance variables of Exception, in the order of its definition, and
// that of MessageNotUnderstood, which follows those of Exception
constexpr size_t TagIndex = 0;
constexpr size_t MessageTextIndex = 1;
constexpr size_t ReceiverIndex = 9;
constexpr size_t MessageSelectorIndex = 0;

// A block that sends a message and answers an Array of the result, or one of
// the error or warning that the message signalled and the methods of the
// frames from the one that signalled it on. Other notifications resume.
constexpr const char* GuardSource =
	"[:receiver :selector :arguments | [Array with: (receiver perform: selector withArguments: arguments)] on: Error, Warning do: [:exception | "
	"| methods | methods := Array new: 16. "
	"[| frame | frame := exception signalFrame. 1 to: methods size do: [:i | (frame isNil or: [frame index = 0]) ifFalse: [methods at: i put: frame method. frame := frame sender]]] "
	"on: Error do: [:error | error return: nil]. "
	"exception return: (Array with: exception with: methods)]]";

std::string_view TextOf( Oop string )
{
	const BytesOte* ote = FromOop<BytesOte*>( string );
	return std::string_view( reinterpret_cast<const char*>( ote->m_location->m_fields ), ote->BytesSize() );
}

bool IsText( Oop object )
{
	if( IsIntegerObject( object ) )
		return false;
	const BehaviorOte* behavior = FromOop<Ote*>( object )->m_oteClass;
	return behavior == Pointers.ClassAnsiString || behavior == Pointers.ClassUtf8String || behavior == Pointers.ClassSymbol;
}

std::string ClassNameOf( Oop object )
{
	const BehaviorOte* behavior = ObjectMemory::FetchClassOf( object );
	if( behavior->IsMetaclass() )
		return "a class";
	return std::string( TextOf( reinterpret_cast<const PointersOte*>( behavior )->m_location->m_fields[ Class::NameIndex ] ) );
}
} // namespace

///////////////////////////////////////////////////////////////////////////////
// The singletons

void KernelBuilder::MakeSingletons()
{
	PointersOte* processor = MakeProcessor();
	_Pointers.Scheduler = reinterpret_cast<SchedulerOte*>( processor );
	const Oop binding = FindBinding( ToOop( m_smalltalk ), "Processor" );
	if( binding == ToOop( Pointers.Nil ) )
		Error( "Smalltalk has no global Processor" );
	else
		Put( FromOop<PointersOte*>( binding ), VariableBinding::ValueIndex, processor );

	MakeMemoryManager();

	// The library of the VM, from which the image opens the others
	// (ExternalLibrary class>>onStartup)
	PointersOte* vmLibrary = NewInstance( "VMLibrary", ClassNamed( "VMLibrary" )->m_location->m_instanceSpec.fixedFields );
	SetClassInstanceVariable( "VMLibrary", "default", ToOop( vmLibrary ) );

	// The object that replaces the lost references of weak objects
	PointersOte* corpse = NewInstance( "DeadObject", 0 );
	SetClassVariable( "DeadObject", "Current", ToOop( corpse ) );
	_Pointers.Corpse = ToOop( corpse );
}

PointersOte* KernelBuilder::MakeProcessor()
{
	// As ProcessorScheduler class>>newPriorities:activeProcess: makes it, with
	// the Semaphore that SessionManager>>onStartup: adds. The active process
	// follows once the compiler can make its method.
	std::vector<Oop> lists;
	for( size_t i = 0; i < PriorityCount; i++ )
		lists.push_back( ToOop( NewInstance( "LinkedList", LinkedList::FixedSize ) ) );
	PointersOte* processor = NewInstance( "ProcessorScheduler", ProcessorScheduler::FixedSize );
	Put( processor, ProcessorScheduler::ProcessListsIndex, NewArray( lists ) );
	Put( processor, ProcessorScheduler::PendingReturns, Semaphore::New() );
	Put( processor, ProcessorScheduler::PendingTermsIndex, Semaphore::New() );
	return processor;
}

void KernelBuilder::MakeMemoryManager()
{
	// As MemoryManager>>initialize makes it and registers its objects, which
	// signals the two Semaphores once
	BehaviorOte* behavior = ClassNamed( "MemoryManager" );
	if( behavior == nullptr ) {
		Error( "the base package must define MemoryManager" );
		return;
	}
	PointersOte* manager = NewInstance( "MemoryManager", behavior->m_location->m_instanceSpec.fixedFields );
	ArrayOte* hospice = Array::New( HospiceHighWater * 2 );
	ArrayOte* bereaved = Array::New( BereavedHighWater * 2 );
	SemaphoreOte* lastRequests = Semaphore::New( 1 );
	SemaphoreOte* bereavements = Semaphore::New( 1 );
	Put( manager, LastRequestsIndex, lastRequests );
	Put( manager, HospiceIndex, hospice );
	Put( manager, HospiceHighWaterIndex, IntegerObjectOf( HospiceHighWater ) );
	Put( manager, BereavementsIndex, bereavements );
	Put( manager, BereavedIndex, bereaved );
	Put( manager, BereavedHighWaterIndex, IntegerObjectOf( BereavedHighWater ) );
	Put( manager, GcIntervalIndex, IntegerObjectOf( GcInterval ) );
	Put( manager, LastGcTimeIndex, ZeroPointer );
	Put( manager, LastGcDurationIndex, ZeroPointer );
	SetClassVariable( "MemoryManager", "Current", ToOop( manager ) );

	_Pointers.MemoryManager = reinterpret_cast<MemManOte*>( manager );
	_Pointers.FinalizeQueue = hospice;
	_Pointers.FinalizeSemaphore = lastRequests;
	_Pointers.BereavementQueue = bereaved;
	_Pointers.BereavementSemaphore = bereavements;
}

///////////////////////////////////////////////////////////////////////////////
// The first process

void KernelBuilder::MakeFirstProcess()
{
	// The start-up expression's method, whose receiver is nil
	const Oop nil = ToOop( Pointers.Nil );
	const Oop result = ToOop( CompileForEval( nil, m_startup.c_str(), Pointers.ClassUndefinedObject, Pointers.Nil, CompilerFlags::Default, nil ) );
	const Oop compiled = result == nil ? nil : FromOop<PointersOte*>( result )->m_location->m_fields[ 0 ];
	if( compiled == nil ) {
		Error( "the start-up expression doesn't compile: " + m_startup );
		return;
	}
	ObjectMemory::CountUp( result );
	const CompiledMethod* method = FromOop<MethodOte*>( compiled )->m_location;
	if( method->m_header.envTempCount != 0 ) {
		Error( "the start-up expression needs a Context: " + m_startup );
		ObjectMemory::CountDown( result );
		return;
	}

	// The receiver is in the first slot, the stack temps follow, and then the
	// frame, whose top of stack is its last slot. Its arguments would start at
	// the second slot.
	const size_t temps = method->m_header.stackTempCount;
	const size_t frame = 2 + temps;
	const size_t slots = frame + FrameSize - 1;
	const size_t fixedFields = Pointers.ClassProcess->m_location->m_instanceSpec.fixedFields;
	PointersOte* process = reinterpret_cast<PointersOte*>( ObjectMemory::NewVirtualObject( Pointers.ClassProcess, fixedFields + slots, fixedFields + MaxStack ) );
	if( process == nullptr ) {
		Error( "there is no memory for the first process" );
		ObjectMemory::CountDown( result );
		return;
	}
	process->SetSize( ( fixedFields + slots ) * sizeof( Oop ) );
	auto slot = [ & ]( size_t index, Oop value ) { Store( process, fixedFields + index - 1, value ); };
	slot( 1, nil );
	for( size_t i = 0; i < temps; i++ )
		slot( 2 + i, nil );
	slot( frame + FrameMethodSlot, compiled );
	slot( frame + FrameEnvironmentSlot, ZeroPointer );
	slot( frame + FrameCallerSlot, ZeroPointer );
	slot( frame + FrameIpSlot, ZeroPointer );
	slot( frame + FrameSpSlot, IntegerObjectOf( frame + FrameBpSlot ) );
	slot( frame + FrameBpSlot, IntegerObjectOf( 2 ) );

	// As Process>>setLaunchBlock: sets the process up
	PointersOte* alreadyPrinted = NewInstance( "IdentitySet", SetBase::FixedSize + HashedCapacity( 0 ) );
	Store( alreadyPrinted, SetBase::TallyIndex, ZeroPointer );
	Store( process, AlreadyPrintedIndex, ToOop( alreadyPrinted ) );
	Store( process, CallbackDepthIndex, ZeroPointer );
	Store( process, PriorityIndex, IntegerObjectOf( FirstPriority ) );
	Store( process, FpControlIndex, ClassConstantValue( "Process", "DefaultFpControl" ) );
	Store( process, SuspendedFrameIndex, IntegerObjectOf( frame ) );
	process->BeFinalizable();

	Store( AsPointers( Pointers.Scheduler.get() ), ProcessorScheduler::ActiveProcessIndex, ToOop( process ) );
	ObjectMemory::CountDown( result );
}

Oop KernelBuilder::ClassConstantValue( std::string_view className, std::string_view name )
{
	const BehaviorOte* behavior = ClassNamed( className );
	const Oop binding = behavior == nullptr ? ToOop( Pointers.Nil ) : BindingInClass( ToOop( behavior ), name );
	if( binding == ToOop( Pointers.Nil ) ) {
		Error( std::string( className ) + " must have a class constant " + std::string( name ) );
		return ToOop( Pointers.Nil );
	}
	return FromOop<VariableBindingOte*>( binding )->m_location->m_value;
}

///////////////////////////////////////////////////////////////////////////////
// The start

bool KernelBuilder::Start()
{
	const size_t errorCount = m_errors.Count();
	if( !Interpreter::InitializeAfterLoad() ) {
		Error( "the VM can't start on the kernel" );
		return false;
	}
	m_isRunning = true;
	VmApi::SetServices( this );
	MakeGuard();
	if( m_guard != nullptr ) {
		CompileDeferredMethods();
		// The libraries first, as SessionManager>>basicPrimaryStartup opens them
		RunStep( "VMLibrary default onStartup" );
		RunStep( "ExternalLibrary onStartup" );
		InitializeClasses();
		// Some compile-time expressions need initialized classes
		CompileDeferredMethods();
		ObjectMemory::CountDown( ToOop( m_guard ) );
		m_guard = nullptr;
	}
	VmApi::SetServices( nullptr );
	return m_errors.Count() == errorCount;
}

void KernelBuilder::CompileDeferredMethods()
{
	const std::vector<DeferredMethod> deferred = std::move( m_deferred );
	m_deferred.clear();
	for( const auto& each : deferred )
		CompileMethod( m_classes[ m_classIndex.find( each.method->className )->second ], *each.method );
}

void KernelBuilder::InitializeClasses()
{
	// In the order of Class class>>allClasses: by depth in the hierarchy, and
	// with no particular order at the same depth
	std::vector<const KernelClass*> ordered;
	for( const auto& each : m_classes )
		ordered.push_back( &each );
	std::stable_sort( ordered.begin(), ordered.end(), [ this ]( const KernelClass* a, const KernelClass* b ) { return Depth( *a ) < Depth( *b ); } );
	SymbolOte* initialize = Intern( "initialize" );
	std::vector<const KernelClass*> waiting;
	for( const KernelClass* each : ordered ) {
		if( Implements( reinterpret_cast<BehaviorOte*>( each->metaclassOte ), initialize ) )
			waiting.push_back( each );
	}

	// An initializer that fails may need one that comes later, so the failed
	// ones run again for as long as fewer of them fail
	std::vector<FailedStep> failures;
	while( !waiting.empty() ) {
		std::vector<const KernelClass*> failed;
		failures.clear();
		for( const KernelClass* each : waiting ) {
			std::string failure;
			const Oop answer = Guarded( ToOop( each->classOte ), "initialize", {}, failure );
			if( answer == 0 ) {
				failed.push_back( each );
				failures.push_back( { each->definition->name + " initialize", failure } );
				continue;
			}
			ObjectMemory::CountDown( answer );
			// Character's start-up fills the tables that the methods with
			// Character constants need
			if( each->definition->name == "Character" ) {
				RunStep( "Character onStartup" );
				CompileDeferredMethods();
			}
		}
		if( failed.size() == waiting.size() )
			break;
		waiting = std::move( failed );
	}
	m_failedSteps.insert( m_failedSteps.end(), failures.begin(), failures.end() );
}

bool KernelBuilder::SendToClass( std::string_view className, std::string_view selector )
{
	std::string failure;
	const Oop answer = Guarded( ToOop( ClassNamed( className ) ), selector, {}, failure );
	if( answer == 0 ) {
		m_failedSteps.push_back( { std::string( className ) + " " + std::string( selector ), failure } );
		return false;
	}
	ObjectMemory::CountDown( answer );
	return true;
}

bool KernelBuilder::RunStep( std::string_view expression )
{
	const Oop nil = ToOop( Pointers.Nil );
	const Oop result = ToOop( CompileForEval( nil, std::string( expression ).c_str(), Pointers.ClassUndefinedObject, Pointers.Nil, CompilerFlags::Default, nil ) );
	const Oop compiled = result == nil ? nil : FromOop<PointersOte*>( result )->m_location->m_fields[ 0 ];
	if( compiled == nil ) {
		m_failedSteps.push_back( { std::string( expression ), "it doesn't compile" } );
		return false;
	}
	ObjectMemory::CountUp( result );
	std::string failure;
	const Oop answer = Guarded( compiled, "value", {}, failure );
	ObjectMemory::CountDown( result );
	if( answer == 0 ) {
		m_failedSteps.push_back( { std::string( expression ), failure } );
		return false;
	}
	ObjectMemory::CountDown( answer );
	return true;
}

size_t KernelBuilder::Depth( const KernelClass& kernelClass ) const
{
	size_t depth = 0;
	for( const ClassDefinition* each = kernelClass.definition; !each->superclassName.empty(); depth++ )
		each = m_classes[ m_classIndex.find( each->superclassName )->second ].definition;
	return depth;
}

bool KernelBuilder::Implements( BehaviorOte* behavior, SymbolOte* selector ) const
{
	// The selectors are in the dictionary's indexed variables, at the place of
	// their identity hash masked by the capacity, a power of 2, or after it. A
	// class without methods has no dictionary.
	if( ToOop( behavior->m_location->m_methodDictionary.get() ) == ToOop( Pointers.Nil ) )
		return false;
	const PointersOte* dictionary = AsPointers( behavior->m_location->m_methodDictionary.get() );
	const size_t capacity = dictionary->PointersSize() - MethodDictionary::FixedSize;
	for( size_t index = selector->IdentityHash() & ( capacity - 1 );; index = ( index + 1 ) & ( capacity - 1 ) ) {
		const Oop key = dictionary->m_location->m_fields[ MethodDictionary::FixedSize + index ];
		if( key == ToOop( selector ) )
			return true;
		if( key == ToOop( Pointers.Nil ) )
			return false;
	}
}

void KernelBuilder::MakeGuard()
{
	// Smalltalk evaluates the expression, which answers the block
	const Oop nil = ToOop( Pointers.Nil );
	const Oop result = ToOop( CompileForEval( nil, GuardSource, Pointers.ClassUndefinedObject, Pointers.Nil, CompilerFlags::Default, nil ) );
	const Oop compiled = result == nil ? nil : FromOop<PointersOte*>( result )->m_location->m_fields[ 0 ];
	if( compiled == nil ) {
		Error( "the guard block doesn't compile" );
		return;
	}
	ObjectMemory::CountUp( result );
	const Oop guard = VirtualMachine::Current().Calls().Perform( compiled, Intern( "value" ) );
	ObjectMemory::CountDown( result );
	if( IsIntegerObject( guard ) || FromOop<Ote*>( guard )->m_oteClass != Pointers.ClassBlockClosure ) {
		Error( "the guard expression doesn't answer a block" );
		ObjectMemory::CountDown( guard );
		return;
	}
	m_guard = FromOop<BlockOte*>( guard );
}

Oop KernelBuilder::Guarded( Oop receiver, std::string_view selector, const std::vector<Oop>& arguments, std::string& failure )
{
	// The message's parts are held by the Array while Smalltalk runs
	ArrayOte* message = NewArray( { receiver, ToOop( Intern( selector ) ), ToOop( NewArray( arguments ) ) } );
	ObjectMemory::CountUp( ToOop( message ) );
	const Oop result = VirtualMachine::Current().Calls().PerformWithArguments( ToOop( m_guard ), Intern( "value:value:value:" ), ToOop( message ) );
	ObjectMemory::CountDown( ToOop( message ) );

	Oop answer = 0;
	const bool isArray = !IsIntegerObject( result ) && FromOop<Ote*>( result )->m_oteClass == Pointers.ClassArray;
	if( isArray && FromOop<ArrayOte*>( result )->PointersSize() == 1 ) {
		answer = FromOop<ArrayOte*>( result )->m_location->m_elements[ 0 ];
		ObjectMemory::CountUp( answer );
	} else if( isArray ) {
		const Oop* elements = FromOop<ArrayOte*>( result )->m_location->m_elements;
		failure = ExceptionDescription( elements[ 0 ] ) + StackDescription( elements[ 1 ] );
	} else {
		failure = ExceptionDescription( result );
	}
	ObjectMemory::CountDown( result );
	return answer;
}

std::string KernelBuilder::StackDescription( Oop methods ) const
{
	// The methods of the frames, the innermost first
	std::string text;
	if( IsIntegerObject( methods ) || FromOop<Ote*>( methods )->m_oteClass != Pointers.ClassArray )
		return text;
	const ArrayOte* array = FromOop<ArrayOte*>( methods );
	for( size_t i = 0; i < array->PointersSize(); i++ ) {
		const Oop method = array->m_location->m_elements[ i ];
		if( IsIntegerObject( method ) || method == ToOop( Pointers.Nil ) )
			break;
		const Oop* fields = FromOop<PointersOte*>( method )->m_location->m_fields;
		const Oop methodClass = fields[ CompiledMethod::MethodClassIndex ];
		text += i == 0 ? " in " : " < ";
		if( ObjectMemory::IsMetaclass( FromOop<Ote*>( methodClass ) ) )
			text += std::string( TextOf( FromOop<PointersOte*>( FromOop<PointersOte*>( methodClass )->m_location->m_fields[ MetaClass::InstanceClassIndex ] )->m_location->m_fields[ Class::NameIndex ] ) ) + " class";
		else if( FromOop<Ote*>( methodClass ) != Pointers.Nil.get() )
			text += std::string( TextOf( FromOop<PointersOte*>( methodClass )->m_location->m_fields[ Class::NameIndex ] ) );
		const Oop selector = fields[ CompiledMethod::SelectorIndex ];
		text += ">>" + ( IsText( selector ) ? std::string( TextOf( selector ) ) : std::string( "?" ) );
	}
	return text;
}

std::string KernelBuilder::ExceptionDescription( Oop exception ) const
{
	// Its class, its text if it has one, and for a message that isn't
	// understood the receiver's class and the selector
	if( IsIntegerObject( exception ) || exception == ToOop( Pointers.Nil ) )
		return "no answer";
	std::string text = ClassNameOf( exception );
	const Oop* fields = FromOop<PointersOte*>( exception )->m_location->m_fields;
	if( IsText( fields[ MessageTextIndex ] ) )
		text += " '" + std::string( TextOf( fields[ MessageTextIndex ] ) ) + "'";
	if( text == "MessageNotUnderstood" ) {
		text += ": " + ClassNameOf( fields[ ReceiverIndex ] );
		const Oop message = fields[ TagIndex ];
		if( !IsIntegerObject( message ) && FromOop<Ote*>( message )->m_oteClass == Pointers.ClassMessage ) {
			const Oop selector = FromOop<PointersOte*>( message )->m_location->m_fields[ MessageSelectorIndex ];
			if( IsText( selector ) )
				text += ">>" + std::string( TextOf( selector ) );
		}
	}
	return text;
}
