/*
============
Interpreter.cpp
============
Implementation of Smalltalk interpreter
*/

#include "pch.h"
#include "Ist.h"
#include "RcVm.h"

#include "Interpreter.h"
#include "AsyncEvents.h"
#include "CallIn.h"
#include "ObjectMemory.h"
#include "ConstantSpace.h"
#include "ObjectHeap.h"
#include "ObjectTable.h"
#include "MemoryChecker.h"
#include "ImageLoader.h"
#include "ProcessScheduler.h"
#include "FinalizationQueues.h"
#include "OverlappedCall.h"
#include "VmException.h"
#include "VirtualMachine.h"
#include "CharacterMaps.h"
#include "WindowBridge.h"
#include "VirtualMemoryStats.h"

// Smalltalk classes
#include "StProcess.h"
#include "StArray.h"
#include "StString.h"
#include "StContext.h"
#include "StMethod.h" // To determine if in primitive when fault occurs
#include "StByteArray.h"
#include "StBlockClosure.h"
#include "StInteger.h"
#include "FatalExit.h"
#include "CrashDump.h"
#include "ObjectPrinter.h"

using namespace St;

#ifdef _DEBUG
static size_t nTotalBlocksAllocated = 0;
#endif

static_assert( sizeof( Registers ) <= 64 );
alignas( 64 ) Registers Interpreter::m_registers = { 0, 0, 0, 0, 0, 0, 0, 0 };

SymbolOte* Interpreter::m_oopMessageSelector;

// Object table overflows while asynchronous GC was disabled, reported when it
// is enabled again
size_t Interpreter::m_nOtOverflows;

DWORD Interpreter::m_dwThreadId;
HANDLE Interpreter::m_hThread;

BOOL Interpreter::m_bStepping;

bool Interpreter::m_bAsyncGcDisabled;
bool Interpreter::m_bShutDown;

unsigned Interpreter::m_numberOfProcessors;

//==========
// Initialise
//==========
bool Interpreter::Initialize( ImageFile& imageFile )
{
	if( !InitializeBeforeLoad() )
		return false;

	// Load in the basic image. We do this here to avoid allocating memory
	// in the static constructor of the ObjectMemory class.
	//

	if( !ImageLoader( imageFile ).Load() )
		return false;

	ObjectHeap::Compact();
	return InitializeAfterLoad();
}

bool Interpreter::InitializeEmpty()
{
	constexpr size_t initialEntries = 512 * 1024;
	return InitializeBeforeLoad() && ObjectTable::Allocate( ObjectTable::MaxSizeLimit, initialEntries );
}

bool Interpreter::InitializeBeforeLoad()
{
	m_bShutDown = m_bAsyncGcDisabled = m_bStepping = false;
	m_nOtOverflows = 0;

	VirtualMachine::Current().Events().Initialize();
	m_dwThreadId = ::GetCurrentThreadId();
	HANDLE hProc = GetCurrentProcess();
	VERIFY( ::DuplicateHandle( hProc, GetCurrentThread(), hProc, &m_hThread, 0, FALSE, DUPLICATE_SAME_ACCESS ) );

	// We know that the static_partitioner returns the same number of chunks as there are logical cores
	m_numberOfProcessors = concurrency::static_partitioner()._Get_num_chunks( 0 );

	if( !VirtualMachine::Current().Windows().CreateVmWindow() )
		return false;

	if( !VirtualMachine::Current().Characters().Initialize() )
		return false;

	OverlappedCall::Initialize();

	// ObjectMemory is an entirely static class, so to avoid an instance
	return ObjectMemory::Initialize();
}

bool Interpreter::InitializeAfterLoad()
{
	// This must now be done after load so Pointers.Nil available
	if( !VirtualMachine::Current().Timer().Initialize() )
		return false;

	VirtualMachine::Current().Windows().InitializeAfterLoad();

	InitializeHandles();

	InitializeVmReferences();

#ifdef _DEBUG
	MemoryChecker::CheckReferences(); // If this fails, the saved image has a ref. count problem
#endif

	MethodCache::Flush();

	m_registers.m_pActiveFrame = FirstFrame();
	m_registers.FetchContextRegisters();

#ifdef _DEBUG
	Trace() << L"Startup process: " << ActualActiveProcessPointer() << std::endl;
#endif

	// Populate the ZCT with zero count objects in the startup process' stack
	ZeroCountTable::Populate( m_registers.m_stackPointer );

	VirtualMachine::Current().Calls().Initialize();

	VirtualMachine::Current().Sampler().Initialize();

	// Initialize the image. This must be performed after the above
	// creation of the active context.

	::SetLastError( 0 );

	return VirtualMachine::Current().Windows().InstallCreateHook();
}

void Interpreter::InitializeHandles()
{
	ConstantSpace::MakeWritable();
	_Pointers.KernelHandle = ExternalHandle::New( ::GetModuleHandleW( L"KERNEL32" ) );
	_Pointers.KernelHandle->BeSticky();
	_Pointers.VmHandle = ExternalHandle::New( ModuleInfo::Vm() );
	_Pointers.VmHandle->BeSticky();
	_Pointers.DolphinHandle = ExternalHandle::New( ModuleInfo::Vm() );
	_Pointers.DolphinHandle->BeSticky();
	_Pointers.CrtHandle = ExternalHandle::New( ModuleInfo::Crt() );
	_Pointers.CrtHandle->BeSticky();
	_Pointers.MsgWndHandle = ExternalHandle::New( VirtualMachine::Current().Windows().VmWindow() );
	_Pointers.MsgWndHandle->BeSticky();
	ConstantSpace::MakeReadOnly();
}

#ifdef _DEBUG
void Interpreter::InitializeVmReferenceTable()
{
	if( _Pointers.VmReferences == reinterpret_cast<ArrayOte*>( Pointers.Nil.get() ) ) {
		ArrayOte* newArray = Array::New( vmRefsInitial );
		_Pointers.VmReferences = reinterpret_cast<ArrayOte*>( newArray );
		newArray->BeSticky();
	}

	m_nMaxVmRefs = static_cast<SmallInteger>( _Pointers.VmReferences->PointersSize() );
	m_pVmRefs = _Pointers.VmReferences->m_location->m_elements;

	ASSERT( m_nMaxVmRefs >= vmRefsInitial );

	// Now set up the free list
	const auto loopEnd = m_nMaxVmRefs;
	for( auto i = 0; i < loopEnd; i++ )
		m_pVmRefs[ i ] = IntegerObjectOf( i + 1 );
	m_nFreeVmRef = 0;
}
#endif

void Interpreter::InitializeVmReferences()
{
	ASSERT( IS_ERROR( EXCEPTION_ACCESS_VIOLATION ) );

	ConstantSpace::MakeWritable();
	// We must obviously re-establish pointers every time
#ifdef _DEBUG
	InitializeVmReferenceTable();
#else
	ObjectMemory::StorePointerWithValue( (Oop&) _Pointers.VmReferences, _Pointers.Nil );
#endif

	// Defensive - if this object is changed, it'll all go horribly wrong, so attempt a repair
	if( ObjectMemory::FetchClassOf( (Oop) _Pointers.MarkedBlock ) != _Pointers.ClassBlockClosure ) {
		PointersOte* markedBlock = ObjectMemory::NewPointerObject( _Pointers.ClassBlockClosure, BlockClosure::FixedSize );
		_Pointers.MarkedBlock = reinterpret_cast<BlockOte*>( markedBlock );
		_Pointers.MarkedBlock->BeImmutable();
	}

	BlockClosure* block = _Pointers.MarkedBlock->m_location;
	block->m_outer = _Pointers.Nil;
	block->m_method = reinterpret_cast<MethodOte*>( _Pointers.Nil.get() );
	block->m_receiver = ToOop( _Pointers.Nil );
	*reinterpret_cast<Oop*>( &block->m_info ) = ZeroPointer;
	block->m_initialIp = ZeroPointer;

	// Initialize the various VM circular queues
	VirtualMachine::Current().Events().InitializeQueues();
	VirtualMachine::Current().Finalization().Initialize();

	ObjectMemory::InitializeMemoryManager();

	ProcessScheduler::Initialize();

	if( ObjectMemory::FetchClassOf( Oop( _Pointers.EmptyString ) ) != _Pointers.ClassAnsiString ) {
		_Pointers.EmptyString = AnsiString::New( "" );
		_Pointers.EmptyString->BeImmutable();
	}

	ConstantSpace::MakeReadOnly();

	ObjectMemory::AddVmRefs();
}

void Interpreter::SendStartup( const wchar_t* szImagePath, uintptr_t arg )
{
	// Boost the priority so runs to exclusion of other processes (except timing and weak
	// collection repair)
	ActualActiveProcess()->SetPriority( 8 );

	// Construct argument array
	ArrayOte* oteArgs = Array::NewUninitialized( 2 );
	Array* args = oteArgs->m_location;
	Utf16StringOte* string = Utf16String::New( szImagePath );
	args->m_elements[ 0 ] = ToOop( string );
	string->m_count = 1;
	args->m_elements[ 1 ] = Integer::NewUIntPtr( arg );
	ObjectMemory::CountUp( args->m_elements[ 1 ] );
	// We no longer need to ref. count things we push on the stack, SendVmInterrupt will count
	// down the argument after it has pushed it on the stack, possibly causing its addition to the Zct
	oteArgs->m_count = 1;
	SendVmInterrupt( VmInterrupt::Started, ToOop( oteArgs ) );
}

void Interpreter::ShutDown()
{
	_ASSERTE( !m_bShutDown );
	m_bShutDown = true;
	// Nulling out the handle means that any further attempts to queue APCs, etc, will fail
	HANDLE hThread = InterlockedExchangePointer( &m_hThread, nullptr );

	VirtualMachine::Current().Sampler().Terminate();

	VirtualMachine::Current().Windows().RemoveCreateHook();
	VirtualMachine::Current().Windows().DestroyVmWindow();

	VirtualMachine::Current().Timer().Terminate();
	OverlappedCall::Uninitialize();

	// Close the duplicated main thread handle
	::CloseHandle( hThread );
	VirtualMachine::Current().Events().Terminate();

	ObjectMemory::Terminate();
}

///////////////////////////////////////////////////////////////////////////////
// Sends and primitive results

Oop* Interpreter::PrimitiveSuccess( size_t argCount )
{
	return m_registers.m_stackPointer - argCount;
}

void Interpreter::SendSelectorArgumentCount( SymbolOte* selector, argcount_t argCount )
{
	m_oopMessageSelector = selector;
	SendSelectorToClass( ObjectMemory::FetchClassOf( *( m_registers.m_stackPointer - argCount ) ), argCount );
}

void Interpreter::SendSelectorToClass( BehaviorOte* classPointer, argcount_t argCount )
{
	MethodCache::Entry* pEntry = FindNewMethodInClass( classPointer, argCount );
	ExecuteNewMethod( pEntry->method, argCount );
}

///////////////////////////////////////////////////////////////////////////////
// Properties

bool Interpreter::IsAsyncGcDisabled()
{
	return m_bAsyncGcDisabled;
}

unsigned Interpreter::NumberOfProcessors()
{
	return m_numberOfProcessors;
}

bool Interpreter::IsShuttingDown()
{
	return m_bShutDown;
}

DWORD Interpreter::MainThreadId()
{
	return m_dwThreadId;
}

HANDLE Interpreter::MainThreadHandle()
{
	return m_hThread;
}

Registers& Interpreter::GetRegisters()
{
	return m_registers;
}

StackFrame* Interpreter::ActiveFrame()
{
	return m_registers.m_pActiveFrame;
}

// Always returns the active process, even if a new process is waiting
Process* Interpreter::ActualActiveProcess()
{
	return m_registers.m_pActiveProcess;
}

// Always returns the active process, even if a new process is waiting
ProcessOte* Interpreter::ActualActiveProcessPointer()
{
	return m_registers.m_oteActiveProcess;
}

///////////////////////////////////

#ifdef _DEBUG

static size_t ResizeProcInContext( Registers& reg )
{
	ProcessOte* oteProc = reg.m_oteActiveProcess;
	size_t size = oteProc->Size();
	reg.ResizeProcess();
	if( size != oteProc->Size() && ExecutionTrace::Level() ) {
		tracelock lock( Trace() );
		Trace() << L"Check Refs: Resized proc " << oteProc << L" from "
					<< std::dec << size << L" to " << oteProc->Size() << std::endl;
	}
	return size;
}

// Check references without upsetting the active process's size (otherwise
// this may mask bugs in the Release VM)
void Interpreter::CheckReferences()
{
	assert( ObjectMemory::IsKindOf( m_registers.m_oteActiveProcess, Pointers.ClassProcess ) );
	size_t oldProcSize = ResizeProcInContext( m_registers );
	MemoryChecker::CheckReferences();
	m_registers.m_oteActiveProcess->SetSize( oldProcSize );
}

void Interpreter::CheckReferencesNoFix()
{
	bool asyncGcDisabled = m_bAsyncGcDisabled;
	m_bAsyncGcDisabled = true;
	CheckReferences();
	m_bAsyncGcDisabled = asyncGcDisabled;
}
#endif

///////////////////////////////////////////////////////////////////////////////
// Main Interpreter entry point. Handles OTE overflows and Stack overflows,
// looping through GP/FP faults in primitives too.

void Interpreter::Interpret()
{
	// This is also entered for callbacks, which may come from within a primitive. While the callback's Smalltalk code
	// runs, no primitive is executing, but when the callback exits (always by an exception), the primitive continues.
	const bool wasInPrimitive = m_bInPrimitive;
	__try {
#pragma warning( push )
#pragma warning( disable : 4127 )
		while( true )
#pragma warning( pop )
		{
			// Using Win32 structured exception handling here NOT C++
			DWORD exceptionCode;
			__try {
				m_bInPrimitive = false;
				ByteCodeLoop();
			}
			// I'd like to just test for IS_ERROR() here, but due to some macro nastiness
			// it GPFs in a release build
			__except( ( exceptionCode = GetExceptionCode() ) > static_cast<DWORD>( VmExceptions::CallbackUnwind )
						  ? InterpreterExceptionFilter( GetExceptionInformation() )
						  : EXCEPTION_CONTINUE_SEARCH ) {
				TRACE( L"interpret: Looping after exception %#x\n\r", exceptionCode );
			}
		}
	} __finally {
		m_bInPrimitive = wasInPrimitive;
	}
	// We don't tend to get here as callback returns go to the enclosing exception handler
	ASSERT( FALSE );
}

//////////////////////////////////////////////////////////////////////////////////
// Answer whether a fault occurred in a primitive, which must then be failed.
//
// The bytecode loop stores every change of its copies of the interpreter's registers (IP, SP)
// in m_registers at once, so they're already up to date when a fault occurs: there's nothing to
// recover from the CPU's registers.
//
bool Interpreter::SaveContextAfterFault( const LPEXCEPTION_POINTERS )
{
	return IsInPrimitive();
}

// Answer whether the interpreter is currently executing a primitive (see CallPrimitive in InterpreterBytecodeLoop.cpp)
bool Interpreter::IsInPrimitive()
{
	return m_bInPrimitive;
}

void Interpreter::AbandonStepping()
{
	m_bStepping = false; // We do not want to break now
	VirtualMachine::Current().Sampler().ResetPollCounter();
}

void Interpreter::RecoverFromFault( const LPEXCEPTION_POINTERS pExInfo )
{
	AbandonStepping();
	bool inPrim = SaveContextAfterFault( pExInfo );
	if( inPrim ) {
		DWORD exceptionCode = pExInfo->ExceptionRecord->ExceptionCode;
		ActivatePrimitiveMethod( m_registers.m_oopNewMethod->m_location, static_cast<_PrimitiveFailureCode>( PFC_FROM_NT( exceptionCode ) ) );
	}
}

void Interpreter::SendExceptionInterrupt( VmInterrupt oopInterrupt, const LPEXCEPTION_POINTERS pExInfo )
{
	RecoverFromFault( pExInfo );
#ifdef _DEBUG
	{
		tracelock lock( Trace() );
		Trace() << std::hex << pExInfo->ExceptionRecord->ExceptionCode << L" exception trapped in " << *m_registers.m_pMethod << std::endl;
	}
#endif
	SendVmInterrupt( oopInterrupt, ToOop( ByteArray::NewWithRef( sizeof( EXCEPTION_RECORD ), pExInfo->ExceptionRecord ) ) );
}

// Access violations are trapped (and passed to Smalltalk as exceptions) unless the environment variable
// DOLPHIN_DISABLE_GPF_TRAP is set to a value other than 0, so that a debugger can see where they happen.
static BOOL WantGpfTrap()
{
	wchar_t value[ 2 ];
	DWORD length = ::GetEnvironmentVariableW( L"DOLPHIN_DISABLE_GPF_TRAP", value, static_cast<DWORD>( std::size( value ) ) );
	return length == 0 || ( length == 1 && value[ 0 ] == L'0' );
}

static BOOL PleaseTrapGpfs()
{
	static BOOL TrapEm = -1;
	if( TrapEm == -1 )
		TrapEm = WantGpfTrap();
	return TrapEm;
}

// The MXCSR status flags of a floating point exception: those in the fault's
// context, and the one its exception code names, since the CRT's maths
// functions raise their exceptions in software, without setting a flag.
static uint32_t FpStatusFlagsOf( const LPEXCEPTION_POINTERS pExInfo )
{
	constexpr uint32_t InvalidFlag = 0x01;
	constexpr uint32_t DenormalFlag = 0x02;
	constexpr uint32_t ZeroDivideFlag = 0x04;
	constexpr uint32_t OverflowFlag = 0x08;
	constexpr uint32_t UnderflowFlag = 0x10;
	constexpr uint32_t InexactFlag = 0x20;

	uint32_t flags = pExInfo->ContextRecord->MxCsr & 0x3F;
	switch( pExInfo->ExceptionRecord->ExceptionCode ) {
	case EXCEPTION_FLT_INVALID_OPERATION:
		return flags | InvalidFlag;
	case EXCEPTION_FLT_DENORMAL_OPERAND:
		return flags | DenormalFlag;
	case EXCEPTION_FLT_DIVIDE_BY_ZERO:
		return flags | ZeroDivideFlag;
	case EXCEPTION_FLT_OVERFLOW:
		return flags | OverflowFlag;
	case EXCEPTION_FLT_UNDERFLOW:
		return flags | UnderflowFlag;
	case EXCEPTION_FLT_INEXACT_RESULT:
		return flags | InexactFlag;
	default:
		return flags;
	}
}

// Exception filter to handle continuable win32 exceptions for the interpreter, may return
// EXCEPTION_EXECUTE_HANDLER, in which case the interpreter loops - this is how GP faults
// and FP faults in primitives are handled.
int Interpreter::InterpreterExceptionFilter( const LPEXCEPTION_POINTERS pExInfo )
{
	EXCEPTION_RECORD* pExRec = pExInfo->ExceptionRecord;
	if( pExRec->ExceptionFlags == EXCEPTION_NONCONTINUABLE )
		return EXCEPTION_CONTINUE_SEARCH;

	DWORD exceptionCode = pExRec->ExceptionCode;

	// Non-errors are supposed to have been filtered out before we get here
	// if they haven't it won't be a disaster, but it won't be as efficient
	// as it might be, as we'll end up doing a lot of work for the VM
	// callback exits.
	ASSERT( exceptionCode > static_cast<DWORD>( VmExceptions::CallbackUnwind ) );

	int action = EXCEPTION_CONTINUE_SEARCH;
	switch( exceptionCode ) {
	case EXCEPTION_ACCESS_VIOLATION:
		action = MemoryExceptionFilter( pExInfo );

		if( action == EXCEPTION_CONTINUE_SEARCH ) {
			void* pExceptionAddr = reinterpret_cast<void*>( pExRec->ExceptionInformation[ 1 ] );
			bool bConstWrite = pExRec->ExceptionInformation[ 0 ] != 0 &&
							   ConstantSpace::Includes( pExceptionAddr );

			if( bConstWrite ) {
				SendExceptionInterrupt( VmInterrupt::ConstWrite, pExInfo );
				action = EXCEPTION_EXECUTE_HANDLER;
			} else if( IsInPrimitive() && PleaseTrapGpfs() ) {
				SendExceptionInterrupt( VmInterrupt::AccessViolation, pExInfo );
				action = EXCEPTION_EXECUTE_HANDLER;
			}
			// else
			//		continue search for next handler, if any
		}
		break;

	case STATUS_NO_MEMORY:
		action = OutOfMemory( pExInfo );
		break;

	case EXCEPTION_INT_DIVIDE_BY_ZERO: {
		bool inPrim = SaveContextAfterFault( pExInfo );
		if( inPrim )
			ActivatePrimitiveMethod( m_registers.m_oopNewMethod->m_location, _PrimitiveFailureCode::IntegerDivideByZero );
#ifdef _DEBUG
		{
			tracelock lock( Trace() );
			Trace() << L"Divide by zero in " << *m_registers.m_pMethod << std::endl;
		}
#endif
		SendZeroDivideInterrupt( pExInfo );
		action = EXCEPTION_EXECUTE_HANDLER;
	} break;

	case EXCEPTION_FLT_STACK_CHECK:
		if( PleaseTrapGpfs() ) {
			_fpreset(); // Reinitialise the floating-point unit
			SendExceptionInterrupt( VmInterrupt::FpStack, pExInfo );
			action = EXCEPTION_EXECUTE_HANDLER;
		}
		break;

	case EXCEPTION_INT_OVERFLOW:
	case EXCEPTION_PRIV_INSTRUCTION:
	case EXCEPTION_ILLEGAL_INSTRUCTION:
		if( IsInPrimitive() && PleaseTrapGpfs() ) {
			SendExceptionInterrupt( VmInterrupt::Exception, pExInfo );
#ifdef _DEBUG
			{
				tracelock lock( Trace() );
				Trace() << L"Unhandled exception " << exceptionCode << L" in " << *m_registers.m_pMethod << std::endl;
			}
#endif
			action = EXCEPTION_EXECUTE_HANDLER;
		}
		break;

	case static_cast<DWORD>( VmExceptions::CrtFault ):
		if( IsInPrimitive() ) {
			SendExceptionInterrupt( VmInterrupt::CrtFault, pExInfo );
			action = EXCEPTION_EXECUTE_HANDLER;
		}
		break;

	case static_cast<DWORD>( VmExceptions::DumpStatus ):
		CrashDump::Write( pExInfo, VirtualMachine::Current().ImagePath().c_str() );
		return EXCEPTION_CONTINUE_EXECUTION;

	case static_cast<DWORD>( VmExceptions::Exit ):
		break;

	case EXCEPTION_FLT_DENORMAL_OPERAND:
	case EXCEPTION_FLT_DIVIDE_BY_ZERO:
	case EXCEPTION_FLT_INEXACT_RESULT:
	case EXCEPTION_FLT_INVALID_OPERATION:
	case EXCEPTION_FLT_OVERFLOW:
	case EXCEPTION_FLT_UNDERFLOW:
	case STATUS_FLOAT_MULTIPLE_FAULTS:
	case STATUS_FLOAT_MULTIPLE_TRAPS:
		ActualActiveProcess()->ResetFp();
		// Keep the fault's status flags, which ResetFp cleared, so that the
		// image's handler can read what happened. Setting a flag doesn't raise
		// an exception, even if it is unmasked.
		_mm_setcsr( _mm_getcsr() | FpStatusFlagsOf( pExInfo ) );
		AbandonStepping();
		if( SaveContextAfterFault( pExInfo ) )
			ActivatePrimitiveMethod( m_registers.m_oopNewMethod->m_location, static_cast<_PrimitiveFailureCode>( PFC_FROM_NT( exceptionCode ) ) );
		action = _fpieee_flt( exceptionCode, pExInfo, IeeeFpHandler );
		break;
	}

	return action;
}

void Interpreter::SendZeroDivideInterrupt( const LPEXCEPTION_POINTERS pExInfo )
{
	// The dividend is in RAX
	SendVmInterrupt( VmInterrupt::ZeroDivide, Integer::NewSigned64WithRef( static_cast<SmallInteger>( pExInfo->ContextRecord->Rax ) ) );
}

int Interpreter::OutOfMemory( const LPEXCEPTION_POINTERS pExInfo )
{
	// A request for more than an object can hold fails however much memory there
	// is, so it doesn't mean that memory is short
	const EXCEPTION_RECORD* pExRec = pExInfo->ExceptionRecord;
	const bool isTooLarge = pExRec->NumberParameters > 0 && pExRec->ExceptionInformation[ 0 ] > Ote::MaxSize;

	VirtualMemoryStats memStats;
	if( !isTooLarge && memStats.Free() < ObjectMemory::MinimumVirtualMemoryAvailable ) {
		FatalExit::ReportSystemException( pExInfo );
		// Won't return to here
	}

	SendExceptionInterrupt( VmInterrupt::NoMemory, pExInfo );
	return EXCEPTION_EXECUTE_HANDLER;
}

int Interpreter::IeeeFpHandler( _FPIEEE_RECORD* pIeeeFpException )
{
#ifdef _DEBUG
	{
		tracelock lock( Trace() );
		Trace() << L"FP Fault in " << *m_registers.m_pMethod << std::endl;
	}
#endif
	SendVmInterrupt( VmInterrupt::FpFault, ToOop( ByteArray::NewWithRef( sizeof( _FPIEEE_RECORD ), pIeeeFpException ) ) );
	return EXCEPTION_EXECUTE_HANDLER;
}

// Exception filter to handle continuable win32 exceptions caused by object table/process
// stack overflows
int Interpreter::MemoryExceptionFilter( const LPEXCEPTION_POINTERS pExInfo )
{
	LPEXCEPTION_RECORD pExRec = pExInfo->ExceptionRecord;

	// This "filter" is only designed to handle GPFs
	ASSERT( pExRec->ExceptionCode == EXCEPTION_ACCESS_VIOLATION );

	int action = EXCEPTION_CONTINUE_SEARCH;

	// Determine if the fault is a stack overflow, and if so try
	// growing the stack. If the stack has reached max. size, then
	// pass control to the exception handler
	ULONG_PTR address = pExRec->ExceptionInformation[ 1 ];

	VirtualObjectHeader* pBase = ActualActiveProcess()->Header();
	uintptr_t activeProcAlloc = pBase->CurrentAllocation();
	uintptr_t dwNext = reinterpret_cast<uintptr_t>( pBase ) + activeProcAlloc;

	if( address >= dwNext && address <= dwNext + sizeof( StackFrame ) ) {
		if( ::VirtualAlloc( LPVOID( dwNext ), ObjectMemory::PageSize, MEM_COMMIT, PAGE_READWRITE ) ) {
			// Note that the max allocation is actually one page greater since we adjust
			// the reserved space to accomodate an overrun page for detection
			if( activeProcAlloc >= pBase->MaxAllocation() ) {
				Trace() << L"Stack max'd out at " << std::hex << activeProcAlloc << std::endl;
				// Even though stack has hit max. we can still continue (to handle the error)
				// We'll just add an interrupt to the queue, which'll be detected later.
				// In order for this to continue to work, the stack must be shrunk at some
				// point after the stack overflow is handled
				// The argument is the stack's size in fields, which, unlike its size in
				// bytes, always fits in a SmallInteger.
				VmInterrupts::Queue( VmInterrupt::StackOverflow, IntegerObjectOf( activeProcAlloc / sizeof( Oop ) ) );
			} else {
				TRACE( L"Stack successfully grown to %u\n\r", pBase->CurrentAllocation() );
			}

			// Whether the stack has max'd out or not, we're going to continue executing
			// and detect the overflow interrupt synchronously (if it was signalled).
			// This avoids any synchronisation issues, and means that in general, we
			// don't have to code defensively where exceptions might be raised.
			action = EXCEPTION_CONTINUE_EXECUTION;

#ifdef _DEBUG
			// Let's see whether we got the rounding correct!
			MEMORY_BASIC_INFORMATION mbi;
			Process* pActive = m_registers.m_pActiveProcess;
			VERIFY( ::VirtualQuery( pActive, &mbi, sizeof( mbi ) ) == sizeof( mbi ) );
			ASSERT( mbi.AllocationBase == pActive->Header() );
			ASSERT( mbi.BaseAddress == mbi.AllocationBase );
			ASSERT( mbi.AllocationProtect == PAGE_NOACCESS );
			ASSERT( mbi.Protect == PAGE_READWRITE );
			ASSERT( mbi.RegionSize == pBase->CurrentAllocation() );
			ASSERT( mbi.State == MEM_COMMIT );
			ASSERT( mbi.Type == MEM_PRIVATE );
#endif
		} else {
			// A crash will soon result, and there's nowt we can do but to terminate
			FatalExit::Raise( IDP_STACK_OVERFLOW, ActualActiveProcessPointer()->WordSize(), dwNext, address, activeProcAlloc );
		}
	} else if( ObjectTable::GrowAt( address ) ) {
#ifdef _DEBUG
		ObjectHeap::TraceCounts();
#endif
		NotifyOtOverflow();
		action = EXCEPTION_CONTINUE_EXECUTION;
	}

	return action;
}

