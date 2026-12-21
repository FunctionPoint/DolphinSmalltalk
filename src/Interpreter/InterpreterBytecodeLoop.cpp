/******************************************************************************

	File: InterpreterBytecodeLoop.cpp

	Description:

	The bytecode interpreter: the dispatch loop, message sends, method and block
	activation, returns, and the primitives that work on the interpreter's
	registers directly (method and block activation, returns).

	The interpreter's registers live in m_registers. The bytecode loop keeps
	copies of the IP, SP and BP for speed, but stores every change in
	m_registers at once, so primitives, exception filters and the garbage
	collector always see the current values. After an instruction that may have
	changed them elsewhere (a send, a return, ...), the loop loads its copies
	again.

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "ObjectTable.h"
#include "Interpreter.h"
#include "PrimitivesTable.h"
#include "AsyncEvents.h"
#include "VirtualMachine.h"

#include "StBehavior.h"
#include "StProcess.h"
#include "StMethod.h"
#include "StArray.h"
#include "StContext.h"
#include "StBlockClosure.h"
#include "StAssociation.h"

using namespace St;

// Whether a primitive is executing, for the exception filters: a fault in a primitive fails it
bool Interpreter::m_bInPrimitive = false;

namespace {
constexpr unsigned Op( OpCode code )
{
	return static_cast<unsigned>( code );
}

int16_t ReadInt16( const uint8_t* ip )
{
	int16_t value;
	memcpy( &value, ip, sizeof( value ) );
	return value;
}

uint16_t ReadUint16( const uint8_t* ip )
{
	uint16_t value;
	memcpy( &value, ip, sizeof( value ) );
	return value;
}

int32_t ReadInt32( const uint8_t* ip )
{
	int32_t value;
	memcpy( &value, ip, sizeof( value ) );
	return value;
}

Oop Boolean( bool value )
{
	return Oop( value ? Pointers.True : Pointers.False );
}

Oop StaticValue( Oop binding )
{
	return FromOop<VariableBindingOte*>( binding )->m_location->m_value;
}

Oop& StaticSlot( Oop binding )
{
	return FromOop<VariableBindingOte*>( binding )->m_location->m_value;
}

Context* ContextOf( Oop oteContext )
{
	return FromOop<ContextOte*>( oteContext )->m_location;
}

Context* OuterOf( const Context* context )
{
	return reinterpret_cast<ContextOte*>( context->m_outer.get() )->m_location;
}

Oop* FieldsOf( Oop receiver )
{
	return FromOop<PointersOte*>( receiver )->m_location->m_fields;
}

// Many instructions come in runs that differ only in an index in the opcode (e.g. the 8 short push temp
// instructions). A run has one case in the bytecode loop, which takes the index from the difference with the run's first
// opcode. This table gives the number of each opcode's case. The numbers are consecutive, so that the compiler makes the
// switch a single jump table: with gaps between them it adds a second table, and so another memory access for every
// instruction.
class InstructionRuns
{
public:
	constexpr InstructionRuns()
		: m_cases()
	{
		Add( OpCode::ShortPushInstVar, NumShortPushInstVars );
		Add( OpCode::ShortPushTemp, NumShortPushTemps );
		Add( OpCode::ShortPushContextTemp, NumPushContextTemps );
		Add( OpCode::ShortPushOuterTemp, NumPushOuterTemps );
		Add( OpCode::ShortPushConst, NumShortPushConsts );
		Add( OpCode::ShortPushStatic, NumShortPushStatics );
		Add( OpCode::ShortPushMinusOne, Op( OpCode::ShortPushSelfAndTemp ) - Op( OpCode::ShortPushMinusOne ) );
		Add( OpCode::ShortPushSelfAndTemp, NumShortPushSelfAndTemps );
		Add( OpCode::ShortStoreTemp, NumShortStoreTemps );
		Add( OpCode::ShortPopPushTemp, NumShortPopPushTemps );
		Add( OpCode::PopStoreContextTemp, NumPopStoreContextTemps );
		Add( OpCode::ShortPopStoreOuterTemp, NumPopStoreOuterTemps );
		Add( OpCode::ShortPopStoreInstVar, NumShortPopStoreInstVars );
		Add( OpCode::ShortPopStoreTemp, NumShortPopStoreTemps );
		Add( OpCode::ShortJump, NumShortJumps );
		Add( OpCode::ShortJumpIfFalse, NumShortJumpsIfFalse );
		Add( OpCode::ShortSendWithNoArgs, NumShortSendsWithNoArgs );
		Add( OpCode::ShortSendSelfWithNoArgs, NumShortSendSelfWithNoArgs );
		Add( OpCode::ShortSendWith1Arg, NumShortSendsWith1Arg );
		Add( OpCode::ShortSendWith2Args, NumShortSendsWith2Args );

		uint8_t count = 0;
		for( unsigned i = 0; i < 256; i++ ) {
			// The rest of a run is marked with its first opcode
			if( m_cases[ i ] == 0 )
				m_cases[ i ] = count++;
			else
				m_cases[ i ] = m_cases[ m_cases[ i ] ];
		}
	}

	__forceinline constexpr unsigned CaseOf( OpCode code ) const
	{
		return m_cases[ Op( code ) ];
	}

	__forceinline constexpr unsigned CaseOf( unsigned opcode ) const
	{
		return m_cases[ opcode ];
	}

private:
	constexpr void Add( OpCode run, unsigned count )
	{
		for( unsigned i = 1; i < count; i++ )
			m_cases[ Op( run ) + i ] = static_cast<uint8_t>( Op( run ) );
	}

	uint8_t m_cases[ 256 ];
};

constexpr InstructionRuns instructionRuns;

constexpr unsigned Case( OpCode code )
{
	return instructionRuns.CaseOf( code );
}

// The bytecode loop's copy of one of the interpreter's registers, which the compiler keeps in a CPU register. A change is
// stored in the interpreter's register too, so only a change made elsewhere needs a Load. The functions are forced inline,
// as the loop has so many calls that the compiler would otherwise leave some of them as real calls.
template <class T, T* Registers::*Original>
class RegisterCopy
{
public:
	__forceinline RegisterCopy()
		: m_value( Interpreter::m_registers.*Original )
	{
	}

	RegisterCopy( const RegisterCopy& ) = delete;
	RegisterCopy& operator=( const RegisterCopy& ) = delete;

	__forceinline void Load()
	{
		m_value = Interpreter::m_registers.*Original;
	}

	__forceinline operator T*() const
	{
		return m_value;
	}

	__forceinline T* operator++()
	{
		return Interpreter::m_registers.*Original = ++m_value;
	}

	__forceinline T* operator--()
	{
		return Interpreter::m_registers.*Original = --m_value;
	}

	__forceinline T* operator++( int )
	{
		T* const old = m_value;
		Interpreter::m_registers.*Original = ++m_value;
		return old;
	}

	__forceinline T* operator--( int )
	{
		T* const old = m_value;
		Interpreter::m_registers.*Original = --m_value;
		return old;
	}

	__forceinline void operator+=( ptrdiff_t offset )
	{
		Interpreter::m_registers.*Original = m_value += offset;
	}

	__forceinline void operator-=( ptrdiff_t offset )
	{
		Interpreter::m_registers.*Original = m_value -= offset;
	}

private:
	T* m_value;
};
} // namespace

///////////////////////////////////////////////////////////////////////////////
// Message sends

// Run a primitive, noting that a primitive is executing for the exception filters. A primitive may run other
// primitives (e.g. #perform:), and Smalltalk code in a callback, during which the flag is clear (see interpret()).
inline Oop* Interpreter::CallPrimitive( PrimitiveFp primitive, Oop* const sp, argcount_t argCount )
{
	const bool wasInPrimitive = m_bInPrimitive;
	m_bInPrimitive = true;
	Oop* const result = primitive( sp, argCount );
	m_bInPrimitive = wasInPrimitive;
	return result;
}

// Execute the method m_registers.m_oopNewMethod, whose receiver and arguments are on the stack: run its primitive, and
// if that fails, activate it. Methods without a primitive have PrimitiveActivateMethod, which activates them.
void Interpreter::ExecMethod( PrimitiveFp primitive, argcount_t argCount )
{
#ifdef _DEBUG
	if( ExecutionTrace::IsCounting() )
		ExecutionTrace::CountPrimitive( m_registers.m_oopNewMethod->m_location->m_header.primitiveIndex );
#endif
	Oop* const sp = m_registers.m_stackPointer;
	if( primitive == PrimitiveActivateMethod ) {
		// The usual case, a method without a primitive: not worth an indirect call
		PrimitiveActivateMethod( sp, argCount );
		return;
	}

	Oop* const result = CallPrimitive( primitive, sp, argCount );
	if( !IsIntegerObject( result ) ) {
		// Succeeded: the primitive answers the new stack pointer
		m_registers.m_stackPointer = result;
		return;
	}

	// Failed: the result is the failure code, which goes into the method's first temp
	m_registers.m_stackPointer = sp;
	ActivateNewMethod( m_registers.m_oopNewMethod->m_location, sp, Primitive::FailureCode( result ) );
	if( VirtualMachine::Current().Events().IsPending() )
		MsgSendPoll();
}

// Send the message whose selector is in m_oopMessageSelector to the receiver under the arguments on the stack, looking
// the method up from the class given (the receiver's class, or the superclass for a super send)
void Interpreter::ExecMethodOfClass( BehaviorOte* classPointer, argcount_t argCount )
{
	const SymbolOte* selector = m_oopMessageSelector;
	MethodCache::Entry* pEntry = MethodCache::SlotFor( classPointer, selector );
	if( pEntry->selector == selector && pEntry->classPointer == classPointer ) {
#ifdef _DEBUG
		MethodCache::RecordHit();
#endif
	} else {
		pEntry = FindNewMethodInClassNoCache( classPointer, argCount );
		// If the message wasn't understood, the arguments are now in a Message, and the method is #doesNotUnderstand:
		argCount = pEntry->method->m_location->m_header.argumentCount;
	}

	m_registers.m_oopNewMethod = pEntry->method;
	ExecMethod( pEntry->primitive, argCount );
}

void Interpreter::SendSelectorToReceiver( SymbolOte* selector, argcount_t argCount )
{
	m_oopMessageSelector = selector;
	ExecMethodOfClass( ObjectMemory::FetchClassOf( *( m_registers.m_stackPointer - argCount ) ), argCount );
}

void Interpreter::SendLiteralSelector( size_t literalIndex, argcount_t argCount )
{
	SendSelectorToReceiver( FromOop<SymbolOte*>( m_registers.m_pMethod->m_aLiterals[ literalIndex ] ), argCount );
}

void Interpreter::SendLiteralSelectorToSuper( size_t literalIndex, argcount_t argCount )
{
	const CompiledMethod* method = m_registers.m_pMethod;
	m_oopMessageSelector = FromOop<SymbolOte*>( method->m_aLiterals[ literalIndex ] );
	ExecMethodOfClass( method->m_methodClass->m_location->m_superclass, argCount );
}

// C++ entry point to execute a method (e.g. from #perform:), as the bytecodes do
void Interpreter::ExecuteNewMethod( MethodOte* methodOte, argcount_t argCount )
{
	m_registers.m_oopNewMethod = methodOte;
	ExecMethod( primitivesTable[ methodOte->m_location->m_header.primitiveIndex ], argCount );
}

///////////////////////////////////////////////////////////////////////////////
// Method and block activation

// Create a frame for the method m_registers.m_oopNewMethod, whose receiver and arguments are on the stack up to sp,
// and make it the active frame. The first stack temp (if any) is set to firstTemp, the primitive failure code
// when the method's primitive failed, and the rest to nil.
void Interpreter::ActivateNewMethod( CompiledMethod* method, Oop* sp, Oop firstTemp )
{
	// The IP of the method being suspended, as an offset into its bytecodes
	const ptrdiff_t ipOffset = m_registers.m_instructionPointer - ObjectMemory::ByteAddressOfObject( m_registers.m_pMethod->m_byteCodes );
	m_registers.m_pMethod = method;

	// The base pointer points at the first argument, not the receiver
	Oop* const bp = sp - method->m_header.argumentCount + 1;
	sp++;
	size_t tempCount = method->m_header.stackTempCount;
	if( tempCount != 0 ) {
		*sp++ = firstTemp;
		const Oop nil = Oop( Pointers.Nil );
		while( --tempCount != 0 )
			*sp++ = nil;
	}

	const Process* const process = m_registers.m_pActiveProcess;
	StackFrame* const frame = reinterpret_cast<StackFrame*>( sp );
	frame->m_method = m_registers.m_oopNewMethod;

	// A method needs a Context if it has shared temps, or blocks with ^-returns. The env temp count is one more than
	// the number of shared temps, so that it can show the need for a Context for the latter.
	if( method->m_header.envTempCount == 0 ) {
		frame->m_environment = ZeroPointer;
	} else {
		ContextOte* oteContext = Context::New( method->m_header.envTempCount - 1, process->IndexOf( frame ) );
		frame->m_environment = ToOop( oteContext );
		// The Context is new, so it goes in the Zct; if that reconciles the Zct, the stack must include the frame
		m_registers.m_stackPointer = &frame->m_environment;
		ZeroCountTable::Add( reinterpret_cast<Ote*>( oteContext ) );
	}

	m_registers.m_basePointer = bp;
	StackFrame* const callerFrame = m_registers.m_pActiveFrame;
	frame->m_ip = ZeroPointer;
	frame->m_bp = process->IndexOf( bp );
	// The suspended frame's SP is below the receiver
	callerFrame->m_ip = IntegerObjectOf( ipOffset );
	callerFrame->m_sp = process->IndexOf( bp - 2 );
	frame->m_sp = ZeroPointer;
	frame->m_caller = process->IndexOf( callerFrame );
	m_registers.m_pActiveFrame = frame;

	m_registers.m_stackPointer = &frame->m_bp;
	m_registers.m_instructionPointer = ObjectMemory::ByteAddressOfObject( method->m_byteCodes );

#ifdef _DEBUG
	if( ExecutionTrace::Level() )
		ExecutionTrace::MethodActivated( m_registers );
#endif
}

// Activate a method whose primitive failed, from C++ (e.g. a fault in the primitive, or an overlapped call)
void Interpreter::ActivatePrimitiveMethod( CompiledMethod* method, _PrimitiveFailureCode failureCode )
{
	ActivateNewMethod( method, m_registers.m_stackPointer, static_cast<Oop>( failureCode ) );
}

// The primitive of methods without one
Oop* Interpreter::PrimitiveActivateMethod( Oop* const sp, primargcount_t )
{
	ActivateNewMethod( m_registers.m_oopNewMethod->m_location, sp, Oop( Pointers.Nil ) );
	if( VirtualMachine::Current().Events().IsPending() )
		MsgSendPoll();
	return m_registers.m_stackPointer;
}

// Activate a block, with its receiver and arguments on the stack up to sp. bp points just above the receiver (which
// is the block itself until it's replaced by the receiver captured when the block was created).
void Interpreter::ActivateBlock( BlockOte* oteBlock, Oop* sp, Oop* const bp )
{
	BlockClosure* block = oteBlock->m_location;

	// No ref. counting is needed for the stack slots
	bp[ -1 ] = block->m_receiver;
	sp++;

	const size_t copiedValuesCount = ( oteBlock->Size() - offsetof( BlockClosure, m_copiedValues ) ) / sizeof( Oop );
	for( size_t i = 0; i < copiedValuesCount; i++ )
		sp[ i ] = block->m_copiedValues[ i ];
	sp += copiedValuesCount;

	const Oop nil = Oop( Pointers.Nil );
	for( size_t i = block->m_info.stackTempsCount; i != 0; i-- )
		*sp++ = nil;

	StackFrame* const frame = reinterpret_cast<StackFrame*>( sp );
	const size_t envTempsCount = block->m_info.envTempsCount;
	if( envTempsCount == 0 ) {
		// The block has no shared temps, so the frame's environment is the block itself. This keeps a reference to
		// the block, for the debugger and so it isn't collected.
		frame->m_environment = ToOop( oteBlock );
	} else {
		// The method is needed in the frame in case the Zct is reconciled
		frame->m_method = block->m_method;
		ContextOte* oteContext = Context::New( envTempsCount, Oop( block->m_outer ) );
		frame->m_environment = ToOop( oteContext );
		m_registers.m_stackPointer = &frame->m_environment;
		// The Context must refer to the block before it goes in the Zct: the block
		// is no longer on the stack, so if the Zct is reconciled, it is freed when
		// nothing else refers to it.
		oteBlock->CountUp();
		oteContext->m_location->m_block = oteBlock;
		ZeroCountTable::Add( reinterpret_cast<Ote*>( oteContext ) );
	}

	const Process* const process = m_registers.m_pActiveProcess;
	StackFrame* const callerFrame = m_registers.m_pActiveFrame;
	frame->m_ip = ZeroPointer;
	frame->m_sp = ZeroPointer;
	// The suspended frame's SP is below the receiver
	callerFrame->m_sp = process->IndexOf( bp - 2 );
	m_registers.m_pActiveFrame = frame;

	const ptrdiff_t ipOffset = m_registers.m_instructionPointer - ObjectMemory::ByteAddressOfObject( m_registers.m_pMethod->m_byteCodes );
	frame->m_caller = process->IndexOf( callerFrame );
	callerFrame->m_ip = IntegerObjectOf( ipOffset );
	frame->m_bp = process->IndexOf( bp );

	frame->m_method = block->m_method;
	CompiledMethod* const method = block->m_method->m_location;
	m_registers.m_pMethod = method;
	m_registers.m_stackPointer = &frame->m_bp;
	// The initial IP is one-based
	m_registers.m_instructionPointer = ObjectMemory::ByteAddressOfObject( method->m_byteCodes ) + IntegerValueOf( block->m_initialIp ) - 1;
	m_registers.m_basePointer = bp;

	// Poll here too, so the debugger can break on entry to a block
	if( VirtualMachine::Current().Events().IsPending() )
		MsgSendPoll();
}

///////////////////////////////////////////////////////////////////////////////
// Returns

// Return to the frame with the stack index frameIndex
inline void Interpreter::ShortReturn( Oop result, Oop frameIndex )
{
	ReturnValueToCaller( result, frameIndex );
#ifdef _DEBUG
	if( ExecutionTrace::Level() )
		ExecutionTrace::ReturnedToMethod( m_registers );
#endif
}

// ^-return from a block: return from the block's home method
void Interpreter::FarReturn( Oop result )
{
	StackFrame* const frame = m_registers.m_pActiveFrame;

	// The block's Context leads to the home method's Context, whose outer is the stack index of the home method's frame,
	// or zero if the method has returned
	Oop homeContext;
	Oop outer = Oop( ContextOf( frame->m_environment )->m_outer );
	do {
		homeContext = outer;
		outer = Oop( ContextOf( homeContext )->m_outer );
	} while( !IsIntegerObject( outer ) );

	// The index is one in the stack of the process that runs (or ran) the home method. If that is another process, some
	// other frame may be at that index here, or no frame at all: only the home method's frame has its Context.
	StackFrame* const homeFrame = m_registers.m_pActiveProcess->FrameAt( outer );
	if( outer == ZeroPointer || homeFrame >= frame || homeFrame->m_environment != homeContext ) {
		// The home method has already returned, or isn't on this process' stack: send #cannotReturn: to the Processor
		Oop* const sp = m_registers.m_stackPointer;
		sp[ 1 ] = Oop( Pointers.Scheduler );
		sp[ 2 ] = result;
		m_registers.m_stackPointer = sp + 2;
		SendSelectorToReceiver( Pointers.CannotReturnSelector, 1 );
		return;
	}

	const Oop returnFrame = homeFrame->m_caller;
	if( frame->m_caller == returnFrame )
		ShortReturn( result, returnFrame );
	else
		NonLocalReturnValueTo( result, returnFrame );
}

// ProcessorScheduler>>#returnValue:toFrame:, return the first argument to the frame with the index in the second
Oop* Interpreter::PrimitiveReturn( Oop* const sp, primargcount_t )
{
	const Oop result = *( sp - 1 );
	// The index isn't checked to be that of a frame
	const Oop frameIndex = *sp;
	if( m_registers.m_pActiveFrame->m_caller == frameIndex ) {
		ShortReturn( result, frameIndex );
	} else {
		m_registers.m_stackPointer = sp - 2;
		NonLocalReturnValueTo( result, frameIndex );
	}
	return m_registers.m_stackPointer;
}

// ProcessorScheduler>>#iret:list:, return from an interrupt to the interrupted frame, whose stack index is the first
// argument. The second is the list on which the process was waiting when it was interrupted: nil if it was active, a
// SmallInteger if it was suspended.
Oop* Interpreter::PrimitiveReturnFromInterrupt( Oop* const sp, primargcount_t )
{
	const Oop frameIndex = *( sp - 1 );
	if( !IsIntegerObject( frameIndex ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );

	m_registers.m_stackPointer = sp - 3;
	// Answer the list to the interrupted frame, then pop it again
	ShortReturn( *sp, frameIndex );
	const Oop suspendingList = *m_registers.m_stackPointer--;

	// The process (and its stack) should now be as it was when the interrupt occurred
	if( suspendingList != Oop( Pointers.Nil ) ) {
		// The process was waiting, or suspended: wait or suspend it again, and schedule another
		if( IsIntegerObject( suspendingList ) )
			Reschedule();
		else
			ResuspendActiveOn( FromOop<LinkedListOte*>( suspendingList ) );
	}
	return m_registers.m_stackPointer;
}

///////////////////////////////////////////////////////////////////////////////
// Block evaluation primitives

// BlockClosure>>#value and #value:..., the arguments are not checked
Oop* Interpreter::PrimitiveValue( Oop* const sp, primargcount_t argCount )
{
	Oop* const receiverSlot = sp - argCount;
	BlockOte* oteBlock = FromOop<BlockOte*>( *receiverSlot );
	const BlockClosure* block = oteBlock->m_location;
	if( block->m_info.argumentCount != static_cast<uint8_t>( argCount ) )
		return Primitive::Failure( _PrimitiveFailureCode::WrongNumberOfArgs );

	*receiverSlot = block->m_receiver;
	ActivateBlock( oteBlock, sp, receiverSlot + 1 );
	return m_registers.m_stackPointer;
}

// BlockClosure>>#ifCurtailed: (the unwind block is the argument). The sender must be a method frame. Its receiver is
// replaced by the MarkedBlock, which a non-local return looks for to run the unwind block, and the receiver block
// and unwind block are left on its stack.
Oop* Interpreter::PrimitiveValueOnUnwind( Oop* const sp, primargcount_t )
{
	BlockOte* oteBlock = FromOop<BlockOte*>( *( sp - 1 ) );
	if( oteBlock->m_location->m_info.argumentCount != 0 )
		return Primitive::Failure( _PrimitiveFailureCode::WrongNumberOfArgs );

	StackFrame* const callerFrame = m_registers.m_pActiveFrame;
	// The receiver's ref. count stays the same, as ActivateBlock stores the block in the new frame
	*( m_registers.m_basePointer - 1 ) = Oop( Pointers.MarkedBlock );
	// The new frame's receiver goes above the unwind block
	ActivateBlock( oteBlock, sp + 1, sp + 2 );
	// 2 slots down, for the two blocks: the difference between the Oops of two SmallIntegers
	callerFrame->m_sp -= IntegerObjectOf( 2 ) - ZeroPointer;
	return m_registers.m_stackPointer;
}

///////////////////////////////////////////////////////////////////////////////
// The bytecode loop

// Store into an instance variable of the receiver. If it's out of bounds, or the receiver is immutable, send
// #instVarAt:put: instead, with the IP left at the store instruction (instructionSize bytes before the IP).
// The receiver, index and value are pushed above sp.
inline void Interpreter::StoreInstVar( size_t index, Oop value, Oop* const sp, unsigned instructionSize )
{
	PointersOte* oteReceiver = FromOop<PointersOte*>( *( m_registers.m_basePointer - 1 ) );
	if( static_cast<ptrdiff_t>( index * sizeof( Oop ) ) < oteReceiver->SignedSize() ) {
		ObjectMemory::StorePointerWithValue( oteReceiver->m_location->m_fields[ index ], value );
	} else {
		sp[ 1 ] = ToOop( oteReceiver );
		sp[ 2 ] = IntegerObjectOf( index + 1 );
		sp[ 3 ] = value;
		m_registers.m_stackPointer = sp + 3;
		m_registers.m_instructionPointer -= instructionSize;
		SendSelectorToReceiver( Pointers.instVarAtPutSymbol, 2 );
	}
}

// The Context of an outer temp, from its encoding: the top 3 bits are the depth, the bottom 5 the index
inline Context* Interpreter::OuterContext( size_t depth )
{
	Context* context = ContextOf( m_registers.m_pActiveFrame->m_environment );
	while( depth-- != 0 )
		context = OuterOf( context );
	return context;
}

// The quotient of two SmallIntegers, rounded towards zero, and the remainder. On many processors a 64-bit division
// takes much longer than one of 32 bits, so that is used if both operands are positive and fit.
struct Division
{
	SmallInteger quotient;
	SmallInteger remainder;
};

static __forceinline Division DivideSmallIntegers( SmallInteger dividend, SmallInteger divisor )
{
	if( ( ( dividend | divisor ) >> 32 ) == 0 ) [[likely]] {
		const uint32_t a = static_cast<uint32_t>( dividend );
		const uint32_t b = static_cast<uint32_t>( divisor );
		return { a / b, a % b };
	}
	return { dividend / divisor, dividend % divisor };
}

// The main bytecode loop, entered from Interpret(). It never returns: callback exits and faults leave it by exceptions.
//
// The inner loop executes instructions with its own copies of the IP, SP and BP, and the outer loop makes new copies. So an
// instruction's case ends with break, which leaves the inner loop, or, to save time, with continue. Use continue only where
// nothing was called that can change the IP, SP or BP in m_registers: not after a send, a return, the activation of a block
// or a poll. Storing an object (StorePointerWithValue), adding one to the Zct and answering an integer (StackResult) don't
// change them.
//
// How the compiler allocates CPU registers here makes a large difference to the VM's speed, and small changes can upset it
// (one shared reload after the switch, for example, or __assume( 0 ) as the default case, which stops it inlining anything),
// so compare benchmarks after a change. A constant or mask of more than 32 bits, or one in a conditional move, can take up
// a register for the whole loop, which is then loaded again after every instruction.
void Interpreter::ByteCodeLoop()
{
	for( ;; ) {
		RegisterCopy<uint8_t, &Registers::m_instructionPointer> ip;
		RegisterCopy<Oop, &Registers::m_stackPointer> sp;
		Oop* const bp = m_registers.m_basePointer;

		for( ;; ) {
#ifdef _DEBUG
			if( ExecutionTrace::Level() )
				ExecutionTrace::Instruction( m_registers, ip, sp );
#endif
			const unsigned opcode = *ip;
			++ip;
#ifdef _DEBUG
			if( ExecutionTrace::IsCounting() )
				ExecutionTrace::CountBytecode( opcode );
#endif

			const unsigned caseNumber = instructionRuns.CaseOf( opcode );
			switch( caseNumber ) {
			case Case( OpCode::Break ):
				// The debug break, which is also how the debugger steps
				m_bStepping = FALSE;
				VirtualMachine::Current().Sampler().ResetPollCounter();
				SendVmInterrupt( VmInterrupt::Breakpoint, m_registers.ActiveFrameOop() );
				break;

				// Pushes

			case Case( OpCode::ShortPushInstVar ): {
				const Oop value = FieldsOf( *( bp - 1 ) )[ opcode - Op( OpCode::ShortPushInstVar ) ];
				*++sp = value;
				continue;
			}

			case Case( OpCode::ShortPushTemp ): {
				const Oop value = bp[ opcode - Op( OpCode::ShortPushTemp ) ];
				*++sp = value;
				continue;
			}

			case Case( OpCode::ShortPushContextTemp ): {
				const Oop value = ContextOf( m_registers.m_pActiveFrame->m_environment )->m_tempFrame[ opcode - Op( OpCode::ShortPushContextTemp ) ];
				*++sp = value;
				continue;
			}

			case Case( OpCode::ShortPushOuterTemp ): {
				const Oop value = OuterOf( ContextOf( m_registers.m_pActiveFrame->m_environment ) )->m_tempFrame[ opcode - Op( OpCode::ShortPushOuterTemp ) ];
				*++sp = value;
				continue;
			}

			case Case( OpCode::ShortPushConst ): {
				const Oop value = m_registers.m_pMethod->m_aLiterals[ opcode - Op( OpCode::ShortPushConst ) ];
				*++sp = value;
				continue;
			}

			case Case( OpCode::ShortPushStatic ): {
				const Oop value = StaticValue( m_registers.m_pMethod->m_aLiterals[ opcode - Op( OpCode::ShortPushStatic ) ] );
				*++sp = value;
				continue;
			}

			case Case( OpCode::ShortPushSelf ): {
				const Oop value = *( bp - 1 );
				*++sp = value;
				continue;
			}

			case Case( OpCode::ShortPushTrue ):
				*++sp = Oop( Pointers.True );
				continue;

			case Case( OpCode::ShortPushFalse ):
				*++sp = Oop( Pointers.False );
				continue;

			case Case( OpCode::ShortPushNil ):
				*++sp = Oop( Pointers.Nil );
				continue;

			case Case( OpCode::ShortPushMinusOne ):
				// -1, 0, 1 and 2
				*++sp = IntegerObjectOf( static_cast<SmallInteger>( opcode - Op( OpCode::ShortPushMinusOne ) ) - 1 );
				continue;

			case Case( OpCode::ShortPushSelfAndTemp ): {
				const Oop receiver = *( bp - 1 );
				const Oop value = bp[ opcode - Op( OpCode::ShortPushSelfAndTemp ) ];
				sp[ 1 ] = receiver;
				sp[ 2 ] = value;
				sp += 2;
				continue;
			}

				// Stores into stack temps (no ref. counting, as they're on the stack)

			case Case( OpCode::ShortStoreTemp ):
				bp[ opcode - Op( OpCode::ShortStoreTemp ) ] = *sp;
				continue;

			case Case( OpCode::ShortPopPushTemp ):
				*sp = bp[ opcode - Op( OpCode::ShortPopPushTemp ) ];
				continue;

			case Case( OpCode::PopPushSelf ):
				*sp = *( bp - 1 );
				continue;

			case Case( OpCode::PopDup ):
				*sp = *( sp - 1 );
				continue;

				// Stores into heap objects, which must count up the new value and count down the old

			case Case( OpCode::PopStoreContextTemp ): {
				const Oop value = *sp--;
				ObjectMemory::StorePointerWithValue( ContextOf( m_registers.m_pActiveFrame->m_environment )->m_tempFrame[ opcode - Op( OpCode::PopStoreContextTemp ) ], value );
				continue;
			}

			case Case( OpCode::ShortPopStoreOuterTemp ): {
				const Oop value = *sp--;
				ObjectMemory::StorePointerWithValue( OuterOf( ContextOf( m_registers.m_pActiveFrame->m_environment ) )->m_tempFrame[ opcode - Op( OpCode::ShortPopStoreOuterTemp ) ], value );
				continue;
			}

			case Case( OpCode::ShortPopStoreInstVar ): {
				const size_t index = opcode - Op( OpCode::ShortPopStoreInstVar );
				PointersOte* oteReceiver = FromOop<PointersOte*>( *( bp - 1 ) );
				if( static_cast<ptrdiff_t>( index * sizeof( Oop ) ) < oteReceiver->SignedSize() ) {
					const Oop value = *sp--;
					ObjectMemory::StorePointerWithValue( oteReceiver->m_location->m_fields[ index ], value );
					continue;
				} else {
					// Out of bounds, or immutable: send #instVarAt:put:, with the receiver over the value
					const Oop value = *sp;
					sp[ 0 ] = ToOop( oteReceiver );
					sp[ 1 ] = IntegerObjectOf( index + 1 );
					sp[ 2 ] = value;
					sp += 2;
					ip--;
					SendSelectorToReceiver( Pointers.instVarAtPutSymbol, 2 );
				}
				break;
			}

			case Case( OpCode::ShortPopStoreTemp ):
				bp[ opcode - Op( OpCode::ShortPopStoreTemp ) ] = *sp--;
				continue;

			case Case( OpCode::PopStackTop ):
				sp--;
				continue;

			case Case( OpCode::IncrementStackTop ): {
				const Oop top = *sp;
				if( IsIntegerObject( top ) ) {
					StackResult::IntPtr( sp, IntegerValueOf( top ) + 1 );
					continue;
				} else {
					*++sp = OnePointer;
					SendSelectorToReceiver( Pointers.specialSelectors[ Op( OpCode::SendArithmeticAdd ) - Op( OpCode::ShortSpecialSend ) ], 1 );
				}
				break;
			}

			case Case( OpCode::DecrementStackTop ): {
				const Oop top = *sp;
				if( IsIntegerObject( top ) ) {
					StackResult::IntPtr( sp, IntegerValueOf( top ) - 1 );
					continue;
				} else {
					*++sp = OnePointer;
					SendSelectorToReceiver( Pointers.specialSelectors[ Op( OpCode::SendArithmeticSub ) - Op( OpCode::ShortSpecialSend ) ], 1 );
				}
				break;
			}

			case Case( OpCode::DuplicateStackTop ): {
				const Oop top = *sp;
				*++sp = top;
				continue;
			}

				// Returns

			case Case( OpCode::ReturnSelf ):
				ShortReturn( *( bp - 1 ), m_registers.m_pActiveFrame->m_caller );
				break;

			case Case( OpCode::ReturnTrue ):
				ShortReturn( Oop( Pointers.True ), m_registers.m_pActiveFrame->m_caller );
				break;

			case Case( OpCode::ReturnFalse ):
				ShortReturn( Oop( Pointers.False ), m_registers.m_pActiveFrame->m_caller );
				break;

			case Case( OpCode::ReturnNil ):
				ShortReturn( Oop( Pointers.Nil ), m_registers.m_pActiveFrame->m_caller );
				break;

			case Case( OpCode::ReturnMessageStackTop ):
			case Case( OpCode::ReturnBlockStackTop ): {
				const Oop result = *sp--;
				ShortReturn( result, m_registers.m_pActiveFrame->m_caller );
				break;
			}

			case Case( OpCode::FarReturn ): {
				const Oop result = *sp--;
				FarReturn( result );
				break;
			}

			case Case( OpCode::PopReturnSelf ):
				sp--;
				ShortReturn( *( bp - 1 ), m_registers.m_pActiveFrame->m_caller );
				break;

			case Case( OpCode::Nop ):
				continue;

				// Short jumps: the offset is one more than the index in the opcode, so the shortest jump skips one byte

			case Case( OpCode::ShortJump ):
				ip += opcode - Op( OpCode::ShortJump ) + 1;
				continue;

			case Case( OpCode::ShortJumpIfFalse ): {
				const Oop top = *sp--;
				if( top == Oop( Pointers.False ) ) {
					ip += opcode - Op( OpCode::ShortJumpIfFalse ) + 1;
					continue;
				}
				if( top == Oop( Pointers.True ) )
					continue;
				// Not a boolean: send #mustBeBoolean, retrying the jump if it returns
				ip--;
				sp++;
				SendSelectorToReceiver( Pointers.MustBeBooleanSelector, 0 );
				break;
			}

				// Special sends. Arithmetic on SmallIntegers is done inline, else the selector is sent.

			case Case( OpCode::SendArithmeticAdd ): {
				const Oop receiver = *( sp - 1 );
				const Oop arg = *sp;
				if( IsIntegerObject( receiver ) && IsIntegerObject( arg ) ) {
					sp--;
					// Without the flag bit of one of them the result is an Oop too
					SmallInteger result;
					if( !_add_overflow_i64( 0, static_cast<SmallInteger>( receiver ), static_cast<SmallInteger>( arg - 1 ), &result ) ) [[likely]]
						*sp = static_cast<Oop>( result );
					else
						StackResult::Signed64( sp, IntegerValueOf( receiver ) + IntegerValueOf( arg ) );
					continue;
				} else {
					SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 1 );
				}
				break;
			}

			case Case( OpCode::SendArithmeticSub ): {
				const Oop receiver = *( sp - 1 );
				const Oop arg = *sp;
				if( IsIntegerObject( receiver ) && IsIntegerObject( arg ) ) {
					sp--;
					// Without the flag bit of one of them the result is an Oop too
					SmallInteger result;
					if( !_sub_overflow_i64( 0, static_cast<SmallInteger>( receiver ), static_cast<SmallInteger>( arg - 1 ), &result ) ) [[likely]]
						*sp = static_cast<Oop>( result );
					else
						StackResult::Signed64( sp, IntegerValueOf( receiver ) - IntegerValueOf( arg ) );
					continue;
				} else {
					SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 1 );
				}
				break;
			}

			case Case( OpCode::SendArithmeticLt ):
			case Case( OpCode::SendArithmeticGt ):
			case Case( OpCode::SendArithmeticLe ):
			case Case( OpCode::SendArithmeticGe ):
			case Case( OpCode::SendArithmeticEq ):
			case Case( OpCode::SendArithmeticNe ): {
				const Oop receiver = *( sp - 1 );
				const Oop arg = *sp;
				if( IsIntegerObject( receiver ) && IsIntegerObject( arg ) ) {
					// SmallIntegers compare in the same order as their values
					const SmallInteger a = static_cast<SmallInteger>( receiver );
					const SmallInteger b = static_cast<SmallInteger>( arg );
					bool result;
					switch( opcode ) {
					case Op( OpCode::SendArithmeticLt ):
						result = a < b;
						break;
					case Op( OpCode::SendArithmeticGt ):
						result = a > b;
						break;
					case Op( OpCode::SendArithmeticLe ):
						result = a <= b;
						break;
					case Op( OpCode::SendArithmeticGe ):
						result = a >= b;
						break;
					case Op( OpCode::SendArithmeticEq ):
						result = a == b;
						break;
					default:
						result = a != b;
						break;
					}
					*--sp = Boolean( result );
					continue;
				} else {
					SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 1 );
				}
				break;
			}

			case Case( OpCode::SendArithmeticMul ): {
				const Oop receiver = *( sp - 1 );
				const Oop arg = *sp;
				if( IsIntegerObject( receiver ) && IsIntegerObject( arg ) ) {
					// Only a product that is a SmallInteger is done inline, larger ones are sent
					// (one factor is doubled, so that the product is an Oop without its flag bit)
					SmallInteger product;
					if( !_mul_overflow_i64( IntegerValueOf( receiver ), static_cast<SmallInteger>( arg - 1 ), &product ) ) {
						*--sp = static_cast<Oop>( product ) | 1;
						continue;
					}
				}
				SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 1 );
				break;
			}

			case Case( OpCode::SendArithmeticDivide ): {
				const Oop receiver = *( sp - 1 );
				const Oop arg = *sp;
				if( IsIntegerObject( receiver ) && IsIntegerObject( arg ) ) {
					// Only exact divisions are done inline (and not division by zero, which the primitive handles)
					const SmallInteger b = IntegerValueOf( arg );
					if( b != 0 ) {
						const auto [ quotient, remainder ] = DivideSmallIntegers( IntegerValueOf( receiver ), b );
						if( remainder == 0 ) {
							sp--;
							// SmallInteger minVal / -1 overflows
							StackResult::Signed64( sp, quotient );
							continue;
						}
					}
				}
				SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 1 );
				break;
			}

			case Case( OpCode::SendArithmeticMod ): {
				const Oop receiver = *( sp - 1 );
				const Oop arg = *sp;
				if( IsIntegerObject( receiver ) && IsIntegerObject( arg ) && IntegerValueOf( arg ) != 0 ) {
					// The remainder of the division rounded down, so with the sign of the divisor
					const SmallInteger b = IntegerValueOf( arg );
					SmallInteger remainder = DivideSmallIntegers( IntegerValueOf( receiver ), b ).remainder;
					if( remainder != 0 && ( remainder ^ b ) < 0 )
						remainder += b;
					*--sp = IntegerObjectOf( remainder );
					continue;
				} else {
					SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 1 );
				}
				break;
			}

			case Case( OpCode::SendArithmeticDiv ): {
				const Oop receiver = *( sp - 1 );
				const Oop arg = *sp;
				if( IsIntegerObject( receiver ) && IsIntegerObject( arg ) && IntegerValueOf( arg ) != 0 ) {
					// The quotient rounded down
					const SmallInteger b = IntegerValueOf( arg );
					auto [ quotient, remainder ] = DivideSmallIntegers( IntegerValueOf( receiver ), b );
					if( remainder != 0 && ( remainder ^ b ) < 0 )
						quotient--;
					sp--;
					// SmallInteger minVal // -1 overflows
					StackResult::Signed64( sp, quotient );
					continue;
				} else {
					SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 1 );
				}
				break;
			}

			case Case( OpCode::SendArithmeticBitShift ): {
				const Oop receiver = *( sp - 1 );
				const Oop arg = *sp;
				if( IsIntegerObject( receiver ) && IsIntegerObject( arg ) ) {
					const SmallInteger value = IntegerValueOf( receiver );
					const SmallInteger shift = IntegerValueOf( arg );
					if( shift < 0 ) {
						// Right shifts of 63 or more places lose all the bits
						*--sp = IntegerObjectOf( shift > -63 ? value >> -shift : value >> 63 );
						continue;
					}
					if( value == 0 ) {
						*--sp = ZeroPointer;
						continue;
					}
					// Left shifts that overflow a SmallInteger are sent
					if( shift < 63 ) {
						// The Oop without its flag bit is twice the value, so the result fits if it loses no bits
						const SmallInteger doubled = static_cast<SmallInteger>( receiver - 1 );
						const SmallInteger shifted = doubled << shift;
						if( shifted >> shift == doubled ) {
							*--sp = static_cast<Oop>( shifted ) | 1;
							continue;
						}
					}
				}
				SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 1 );
				break;
			}

			case Case( OpCode::SendArithmeticBitAnd ): {
				const Oop result = *( sp - 1 ) & *sp;
				// The result is a SmallInteger only if both are
				if( IsIntegerObject( result ) ) {
					*--sp = result;
					continue;
				}
				SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 1 );
				break;
			}

			case Case( OpCode::SendArithmeticBitOr ): {
				const Oop receiver = *( sp - 1 );
				const Oop arg = *sp;
				if( IsIntegerObject( receiver ) && IsIntegerObject( arg ) ) {
					*--sp = receiver | arg;
					continue;
				}
				SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 1 );
				break;
			}

			case Case( OpCode::SpecialSendIdentical ): {
				// #== can't be overridden, so is never sent
				const Oop arg = *sp--;
				*sp = Boolean( *sp == arg );
				continue;
			}

			case Case( OpCode::SpecialSendNotIdentical ): {
				const Oop arg = *sp--;
				*sp = Boolean( *sp != arg );
				continue;
			}

				// #value, #value: and #value:value: activate blocks directly, if the receiver is a block with the right
				// number of arguments

			case Case( OpCode::SpecialSendValue0 ): {
				const Oop receiver = *sp;
				if( !IsIntegerObject( receiver ) && FromOop<Ote*>( receiver )->m_oteClass == Pointers.ClassBlockClosure && FromOop<BlockOte*>( receiver )->m_location->m_info.argumentCount == 0 )
					ActivateBlock( FromOop<BlockOte*>( receiver ), sp, sp + 1 );
				else
					SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 0 );
				break;
			}

			case Case( OpCode::SpecialSendValue1 ): {
				const Oop receiver = *( sp - 1 );
				if( !IsIntegerObject( receiver ) && FromOop<Ote*>( receiver )->m_oteClass == Pointers.ClassBlockClosure && FromOop<BlockOte*>( receiver )->m_location->m_info.argumentCount == 1 )
					ActivateBlock( FromOop<BlockOte*>( receiver ), sp, sp );
				else
					SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 1 );
				break;
			}

			case Case( OpCode::SpecialSendValue2 ): {
				const Oop receiver = *( sp - 2 );
				if( !IsIntegerObject( receiver ) && FromOop<Ote*>( receiver )->m_oteClass == Pointers.ClassBlockClosure && FromOop<BlockOte*>( receiver )->m_location->m_info.argumentCount == 2 )
					ActivateBlock( FromOop<BlockOte*>( receiver ), sp, sp - 1 );
				else
					SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 2 );
				break;
			}

				// These special selectors are always sent (#class can be overridden)

			case Case( OpCode::SpecialSendClass ):
			case Case( OpCode::SpecialSendSize ):
			case Case( OpCode::SpecialSendNew ):
				SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 0 );
				break;

			case Case( OpCode::SpecialSendNew1 ):
			case Case( OpCode::SpecialSendBasicNew ):
				SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 1 );
				break;

			case Case( OpCode::SpecialSendAt ): {
				// Done inline for Arrays and ByteArrays
				const Oop receiver = *( sp - 1 );
				const Oop arg = *sp;
				if( !IsIntegerObject( receiver ) && IsIntegerObject( arg ) && IntegerValueOf( arg ) > 0 ) {
					const Ote* oteReceiver = FromOop<const Ote*>( receiver );
					const size_t index = IntegerValueOf( arg );
					if( oteReceiver->IsPointers() ) {
						if( oteReceiver->m_oteClass == Pointers.ClassArray && index <= oteReceiver->PointersSize() ) {
							*--sp = FieldsOf( receiver )[ index - 1 ];
							continue;
						}
					} else if( oteReceiver->m_oteClass == Pointers.ClassByteArray && index <= oteReceiver->Size() ) {
						*--sp = IntegerObjectOf( FromOop<const BytesOte*>( receiver )->m_location->m_fields[ index - 1 ] );
						continue;
					}
				}
				SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 1 );
				break;
			}

			case Case( OpCode::SpecialSendAtPut ): {
				// Done inline for Arrays and ByteArrays. Immutable objects have a negative size, so they're out of bounds.
				const Oop receiver = *( sp - 2 );
				const Oop arg = *( sp - 1 );
				if( !IsIntegerObject( receiver ) && IsIntegerObject( arg ) && IntegerValueOf( arg ) > 0 ) {
					Ote* oteReceiver = FromOop<Ote*>( receiver );
					const SmallInteger index = IntegerValueOf( arg );
					const Oop value = *sp;
					if( oteReceiver->IsPointers() ) {
						if( oteReceiver->m_oteClass == Pointers.ClassArray && index <= oteReceiver->PointersSizeForUpdate() ) {
							ObjectMemory::StorePointerWithValue( FieldsOf( receiver )[ index - 1 ], value );
							*( sp - 2 ) = value;
							sp -= 2;
							continue;
						}
					} else if( oteReceiver->m_oteClass == Pointers.ClassByteArray && index <= oteReceiver->SignedSize() && IsIntegerObject( value ) && static_cast<SmallUinteger>( IntegerValueOf( value ) ) <= 0xFF ) {
						FromOop<BytesOte*>( receiver )->m_location->m_fields[ index - 1 ] = static_cast<uint8_t>( IntegerValueOf( value ) );
						*( sp - 2 ) = value;
						sp -= 2;
						continue;
					}
				}
				SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 2 );
				break;
			}

			case Case( OpCode::SpecialSendBasicClass ):
				*sp = ToOop( ObjectMemory::FetchClassOf( *sp ) );
				continue;

			case Case( OpCode::SpecialSendBasicSize ): {
				const Oop receiver = *sp;
				if( IsIntegerObject( receiver ) ) {
					*sp = ZeroPointer;
					continue;
				}
				const Ote* oteReceiver = FromOop<const Ote*>( receiver );
				size_t size = oteReceiver->Size();
				if( oteReceiver->IsPointers() ) {
					// The number of indexed instance variables
					size = ( size - oteReceiver->m_oteClass->m_location->m_instanceSpec.fixedFields * sizeof( Oop ) ) / sizeof( Oop );
				} else if( oteReceiver->IsNullTerminated() ) {
					// A string: the number of code units, from the encoding in the class's extra spec
					switch( oteReceiver->m_oteClass->m_location->m_instanceSpec.extraSpec ) {
					case 2:
						size /= 2;
						break;
					case 3:
						size /= 4;
						break;
					default:
						break;
					}
				}
				*sp = IntegerObjectOf( size );
				continue;
			}

			case Case( OpCode::SpecialSendBasicAt ): {
				// Done inline for pointer objects
				const Oop receiver = *( sp - 1 );
				const Oop arg = *sp;
				if( !IsIntegerObject( receiver ) && IsIntegerObject( arg ) && IntegerValueOf( arg ) > 0 ) {
					const Ote* oteReceiver = FromOop<const Ote*>( receiver );
					if( oteReceiver->IsPointers() ) {
						const size_t index = IntegerValueOf( arg ) + oteReceiver->m_oteClass->m_location->m_instanceSpec.fixedFields;
						if( index <= oteReceiver->PointersSize() ) {
							*--sp = FieldsOf( receiver )[ index - 1 ];
							continue;
						}
					}
				}
				SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 1 );
				break;
			}

			case Case( OpCode::SpecialSendBasicAtPut ): {
				// Done inline for pointer objects. Immutable objects have a negative size, so they're out of bounds.
				const Oop receiver = *( sp - 2 );
				const Oop arg = *( sp - 1 );
				if( !IsIntegerObject( receiver ) && IsIntegerObject( arg ) && IntegerValueOf( arg ) > 0 ) {
					const Ote* oteReceiver = FromOop<const Ote*>( receiver );
					if( oteReceiver->IsPointers() ) {
						const SmallInteger index = IntegerValueOf( arg ) + oteReceiver->m_oteClass->m_location->m_instanceSpec.fixedFields;
						if( index <= oteReceiver->PointersSizeForUpdate() ) {
							const Oop value = *sp;
							ObjectMemory::StorePointerWithValue( FieldsOf( receiver )[ index - 1 ], value );
							*( sp - 2 ) = value;
							sp -= 2;
							continue;
						}
					}
				}
				SendSelectorToReceiver( Pointers.specialSelectors[ opcode - Op( OpCode::ShortSpecialSend ) ], 2 );
				break;
			}

			case Case( OpCode::SpecialSendIsNil ):
				*sp = Boolean( *sp == Oop( Pointers.Nil ) );
				continue;

			case Case( OpCode::SpecialSendNotNil ):
				*sp = Boolean( *sp != Oop( Pointers.Nil ) );
				continue;

			case Case( OpCode::SpecialSendNot ): {
				const Oop top = *sp;
				if( top == Oop( Pointers.False ) )
					*sp = Oop( Pointers.True );
				else if( top == Oop( Pointers.True ) )
					*sp = Oop( Pointers.False );
				else
					SendSelectorToReceiver( Pointers.exSpecialSelectors[ opcode - Op( OpCode::ShortSpecialSendEx ) ], 0 );
				break;
			}

			case Case( OpCode::IsZero ):
				*sp = Boolean( *sp == ZeroPointer );
				continue;

				// Sends of literal selectors

			case Case( OpCode::ShortSendWithNoArgs ):
				SendLiteralSelector( opcode - Op( OpCode::ShortSendWithNoArgs ), 0 );
				break;

			case Case( OpCode::ShortSendSelfWithNoArgs ): {
				const Oop receiver = *( bp - 1 );
				*++sp = receiver;
				SendLiteralSelector( opcode - Op( OpCode::ShortSendSelfWithNoArgs ), 0 );
				break;
			}

			case Case( OpCode::ShortSendWith1Arg ):
				SendLiteralSelector( opcode - Op( OpCode::ShortSendWith1Arg ), 1 );
				break;

			case Case( OpCode::ShortSendWith2Args ):
				SendLiteralSelector( opcode - Op( OpCode::ShortSendWith2Args ), 2 );
				break;

			case Case( OpCode::PushActiveFrame ): {
				// Update the active process' size, and the active frame's SP, to the current top of stack
				m_registers.ResizeProcess();
				StackFrame* const frame = m_registers.m_pActiveFrame;
				frame->m_sp = m_registers.m_pActiveProcess->IndexOf( sp );
				*++sp = m_registers.m_pActiveProcess->IndexOf( frame );
				break;
			}

				// Double byte instructions

			case Case( OpCode::PushInstVar ): {
				const size_t index = *ip++;
				const Oop value = FieldsOf( *( bp - 1 ) )[ index ];
				*++sp = value;
				continue;
			}

			case Case( OpCode::PushTemp ): {
				const size_t index = *ip++;
				const Oop value = bp[ index ];
				*++sp = value;
				continue;
			}

			case Case( OpCode::PushConst ): {
				const size_t index = *ip++;
				const Oop value = m_registers.m_pMethod->m_aLiterals[ index ];
				*++sp = value;
				continue;
			}

			case Case( OpCode::PushStatic ): {
				const size_t index = *ip++;
				const Oop value = StaticValue( m_registers.m_pMethod->m_aLiterals[ index ] );
				*++sp = value;
				continue;
			}

			case Case( OpCode::StoreInstVar ): {
				const Oop value = *sp;
				const size_t index = *ip++;
				StoreInstVar( index, value, sp, 2 );
				break;
			}

			case Case( OpCode::StoreTemp ): {
				const size_t index = *ip++;
				bp[ index ] = *sp;
				continue;
			}

			case Case( OpCode::StoreStatic ): {
				const Oop value = *sp;
				const size_t index = *ip++;
				ObjectMemory::StorePointerWithValue( StaticSlot( m_registers.m_pMethod->m_aLiterals[ index ] ), value );
				continue;
			}

			case Case( OpCode::PopStoreInstVar ): {
				const size_t index = *ip++;
				const Oop value = *sp--;
				StoreInstVar( index, value, sp, 2 );
				break;
			}

			case Case( OpCode::PopStoreTemp ): {
				const size_t index = *ip++;
				bp[ index ] = *sp--;
				continue;
			}

			case Case( OpCode::PopStoreStatic ): {
				const Oop value = *sp--;
				const size_t index = *ip++;
				ObjectMemory::StorePointerWithValue( StaticSlot( m_registers.m_pMethod->m_aLiterals[ index ] ), value );
				continue;
			}

			case Case( OpCode::PushImmediate ): {
				const int8_t value = static_cast<int8_t>( *ip++ );
				*++sp = IntegerObjectOf( value );
				continue;
			}

			case Case( OpCode::PushChar ): {
				const size_t codePoint = *ip++;
				*++sp = ToOop( ObjectTable::At( ObjectTable::FirstCharacterIdx + codePoint ) );
				continue;
			}

			case Case( OpCode::Send ): {
				// The extension holds the argument count (top 3 bits) and the literal index of the selector (bottom 5)
				const unsigned extension = *ip++;
				SendLiteralSelector( extension & SendXMaxLiteral, extension >> SendXLiteralBits );
				break;
			}

			case Case( OpCode::Supersend ): {
				const unsigned extension = *ip++;
				SendLiteralSelectorToSuper( extension & SendXMaxLiteral, extension >> SendXLiteralBits );
				break;
			}

				// Jumps: the offset is from the next instruction. Backward jumps (loops) poll for interrupts.

			case Case( OpCode::NearJump ): {
				const int8_t offset = static_cast<int8_t>( *ip );
				ip += offset + 1;
				if( !VirtualMachine::Current().Events().IsPending() )
					continue;
				BytecodePoll();
				break;
			}

			case Case( OpCode::NearJumpIfTrue ): {
				const Oop top = *sp--;
				if( top == Oop( Pointers.True ) ) {
					const int8_t offset = static_cast<int8_t>( *ip );
					ip += offset + 1;
					if( !VirtualMachine::Current().Events().IsPending() )
						continue;
					BytecodePoll();
				} else if( top == Oop( Pointers.False ) ) {
					ip++;
					continue;
				} else {
					// Not a boolean: send #mustBeBoolean, retrying the jump if it returns
					ip--;
					sp++;
					SendSelectorToReceiver( Pointers.MustBeBooleanSelector, 0 );
				}
				break;
			}

			case Case( OpCode::NearJumpIfFalse ): {
				const Oop top = *sp--;
				if( top == Oop( Pointers.False ) ) {
					const int8_t offset = static_cast<int8_t>( *ip );
					ip += offset + 1;
					if( !VirtualMachine::Current().Events().IsPending() )
						continue;
					BytecodePoll();
				} else if( top == Oop( Pointers.True ) ) {
					ip++;
					continue;
				} else {
					ip--;
					sp++;
					SendSelectorToReceiver( Pointers.MustBeBooleanSelector, 0 );
				}
				break;
			}

			case Case( OpCode::NearJumpIfNil ): {
				const Oop top = *sp--;
				if( top == Oop( Pointers.Nil ) ) {
					const int8_t offset = static_cast<int8_t>( *ip );
					ip += offset + 1;
					if( !VirtualMachine::Current().Events().IsPending() )
						continue;
					BytecodePoll();
				} else {
					ip++;
					continue;
				}
				break;
			}

			case Case( OpCode::NearJumpIfNotNil ): {
				const Oop top = *sp--;
				if( top != Oop( Pointers.Nil ) ) {
					const int8_t offset = static_cast<int8_t>( *ip );
					ip += offset + 1;
					if( !VirtualMachine::Current().Events().IsPending() )
						continue;
					BytecodePoll();
				} else {
					ip++;
					continue;
				}
				break;
			}

			case Case( OpCode::SendTempWithNoArgs ): {
				// The extension holds the temp index (top 3 bits) and the literal index of the selector (bottom 5)
				const unsigned extension = *ip++;
				const Oop receiver = bp[ extension >> SendXLiteralBits ];
				*++sp = receiver;
				SendLiteralSelector( extension & SendXMaxLiteral, 0 );
				break;
			}

			case Case( OpCode::PushSelfAndTemp ): {
				const Oop receiver = *( bp - 1 );
				const size_t index = *ip++;
				const Oop value = bp[ index ];
				sp[ 1 ] = receiver;
				sp[ 2 ] = value;
				sp += 2;
				continue;
			}

			case Case( OpCode::PushOuterTemp ): {
				const unsigned extension = *ip++;
				const Oop value = OuterContext( extension >> OuterTempIndexBits )->m_tempFrame[ extension & OuterTempMaxIndex ];
				*++sp = value;
				continue;
			}

			case Case( OpCode::StoreOuterTemp ): {
				const unsigned extension = *ip++;
				const Oop value = *sp;
				ObjectMemory::StorePointerWithValue( OuterContext( extension >> OuterTempIndexBits )->m_tempFrame[ extension & OuterTempMaxIndex ], value );
				continue;
			}

			case Case( OpCode::PopStoreOuterTemp ): {
				const unsigned extension = *ip++;
				const Oop value = *sp--;
				ObjectMemory::StorePointerWithValue( OuterContext( extension >> OuterTempIndexBits )->m_tempFrame[ extension & OuterTempMaxIndex ], value );
				continue;
			}

			case Case( OpCode::SendSelfWithNoArgs ): {
				const size_t literalIndex = *ip++;
				const Oop receiver = *( bp - 1 );
				*++sp = receiver;
				SendLiteralSelector( literalIndex, 0 );
				break;
			}

			case Case( OpCode::PushTempPair ): {
				// The extension holds the two temp indices (4 bits each)
				const unsigned extension = *ip++;
				const Oop first = bp[ extension >> 4 ];
				const Oop second = bp[ extension & 0xF ];
				sp[ 1 ] = first;
				sp[ 2 ] = second;
				sp += 2;
				continue;
			}

				// Triple byte instructions

			case Case( OpCode::LongPushConst ): {
				const size_t index = ReadUint16( ip );
				ip += 2;
				const Oop value = m_registers.m_pMethod->m_aLiterals[ index ];
				*++sp = value;
				continue;
			}

			case Case( OpCode::LongPushStatic ): {
				const size_t index = ReadUint16( ip );
				ip += 2;
				const Oop value = StaticValue( m_registers.m_pMethod->m_aLiterals[ index ] );
				*++sp = value;
				continue;
			}

			case Case( OpCode::LongStoreStatic ): {
				const Oop value = *sp;
				const size_t index = ReadUint16( ip );
				ip += 2;
				ObjectMemory::StorePointerWithValue( StaticSlot( m_registers.m_pMethod->m_aLiterals[ index ] ), value );
				continue;
			}

			case Case( OpCode::LongPushImmediate ): {
				const int16_t value = ReadInt16( ip );
				ip += 2;
				*++sp = IntegerObjectOf( value );
				continue;
			}

			case Case( OpCode::LongSend ): {
				const argcount_t argCount = ip[ 0 ];
				const size_t literalIndex = ip[ 1 ];
				ip += 2;
				SendLiteralSelector( literalIndex, argCount );
				break;
			}

			case Case( OpCode::LongSupersend ): {
				const argcount_t argCount = ip[ 0 ];
				const size_t literalIndex = ip[ 1 ];
				ip += 2;
				SendLiteralSelectorToSuper( literalIndex, argCount );
				break;
			}

			case Case( OpCode::LongJump ): {
				const int16_t offset = ReadInt16( ip );
				ip += offset + 2;
				if( !VirtualMachine::Current().Events().IsPending() )
					continue;
				BytecodePoll();
				break;
			}

				// The long conditional jumps are rare, and don't poll

			case Case( OpCode::LongJumpIfTrue ): {
				const Oop top = *sp--;
				if( top == Oop( Pointers.True ) ) {
					ip += ReadInt16( ip ) + 2;
					continue;
				} else {
					ip += 2;
					if( top != Oop( Pointers.False ) ) {
						ip -= 3;
						sp++;
						SendSelectorToReceiver( Pointers.MustBeBooleanSelector, 0 );
					}
				}
				break;
			}

			case Case( OpCode::LongJumpIfFalse ): {
				const Oop top = *sp--;
				if( top == Oop( Pointers.False ) ) {
					ip += ReadInt16( ip ) + 2;
					continue;
				} else {
					ip += 2;
					if( top != Oop( Pointers.True ) ) {
						ip -= 3;
						sp++;
						SendSelectorToReceiver( Pointers.MustBeBooleanSelector, 0 );
					}
				}
				break;
			}

			case Case( OpCode::LongJumpIfNil ): {
				const Oop top = *sp--;
				if( top == Oop( Pointers.Nil ) )
					ip += ReadInt16( ip ) + 2;
				else
					ip += 2;
				continue;
			}

			case Case( OpCode::LongJumpIfNotNil ): {
				const Oop top = *sp--;
				if( top != Oop( Pointers.Nil ) )
					ip += ReadInt16( ip ) + 2;
				else
					ip += 2;
				continue;
			}

			case Case( OpCode::LongPushOuterTemp ): {
				// The extension holds the depth, then the index
				const size_t depth = ip[ 0 ];
				const size_t index = ip[ 1 ];
				ip += 2;
				const Oop value = OuterContext( depth )->m_tempFrame[ index ];
				*++sp = value;
				continue;
			}

			case Case( OpCode::LongStoreOuterTemp ): {
				const size_t depth = ip[ 0 ];
				const size_t index = ip[ 1 ];
				ip += 2;
				const Oop value = *sp;
				ObjectMemory::StorePointerWithValue( OuterContext( depth )->m_tempFrame[ index ], value );
				continue;
			}

				// Increment or decrement a stack temp. The rest of the instruction is a pop and store (or store) of the temp,
				// which runs after a send of #+ or #- if the temp isn't a SmallInteger, or the result would overflow.

			case Case( OpCode::IncrementTemp ):
			case Case( OpCode::IncrementPushTemp ):
			case Case( OpCode::DecrementTemp ):
			case Case( OpCode::DecrementPushTemp ): {
				const bool increment = opcode == Op( OpCode::IncrementTemp ) || opcode == Op( OpCode::IncrementPushTemp );
				const size_t index = ip[ 1 ];
				const Oop value = bp[ index ];
				SmallInteger sum;
				if( IsIntegerObject( value ) && !( increment ? _add_overflow_i64( 0, static_cast<SmallInteger>( value ), 2, &sum ) : _sub_overflow_i64( 0, static_cast<SmallInteger>( value ), 2, &sum ) ) ) {
					const Oop result = static_cast<Oop>( sum );
					bp[ index ] = result;
					if( opcode == Op( OpCode::IncrementPushTemp ) || opcode == Op( OpCode::DecrementPushTemp ) )
						*++sp = result;
					ip += 2;
					continue;
				} else {
					sp[ 1 ] = value;
					sp[ 2 ] = OnePointer;
					sp += 2;
					SendSelectorToReceiver( Pointers.specialSelectors[ ( increment ? Op( OpCode::SendArithmeticAdd ) : Op( OpCode::SendArithmeticSub ) ) - Op( OpCode::ShortSpecialSend ) ], 1 );
				}
				break;
			}

				// Multi-byte instructions

			case Case( OpCode::BlockCopy ): {
				// A 4-byte extension, then the offset of the instruction after the block's bytecodes
				BlockCopyExtension extension;
				memcpy( &extension, ip, sizeof( extension ) );
				const int16_t offset = ReadInt16( ip + 4 );
				// BlockCopy takes the block's initial IP from the IP, and may pop copied values off the stack
				ip += 6;
				BlockOte* oteBlock = BlockCopy( extension );
				sp.Load();
				ip += offset;
				*++sp = ToOop( oteBlock );
				ZeroCountTable::Add( reinterpret_cast<Ote*>( oteBlock ) );
				break;
			}

			case Case( OpCode::ExLongSend ): {
				const argcount_t argCount = ip[ 0 ];
				const size_t literalIndex = ReadUint16( ip + 1 );
				ip += 3;
				SendLiteralSelector( literalIndex, argCount );
				break;
			}

			case Case( OpCode::ExLongSupersend ): {
				const argcount_t argCount = ip[ 0 ];
				const size_t literalIndex = ReadUint16( ip + 1 );
				ip += 3;
				SendLiteralSelectorToSuper( literalIndex, argCount );
				break;
			}

			case Case( OpCode::ExLongPushImmediate ): {
				const int32_t value = ReadInt32( ip );
				ip += 4;
				*++sp = IntegerObjectOf( value );
				continue;
			}

			default:
				// An unused opcode
				__debugbreak();
				break;
			}

			// The instruction may have changed the interpreter's registers
			break;
		}
	}
}
