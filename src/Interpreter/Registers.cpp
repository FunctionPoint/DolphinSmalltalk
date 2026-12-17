/******************************************************************************

	File: Registers.cpp

	Description:

	The members of class Registers, the interpreter's registers.

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "Interpreter.h"

// Smalltalk classes
#include "StExternal.h"
#include "StFloat.h"
#include "StInteger.h"
#include "StString.h"

using namespace St;

///////////////////////////////////////////////////////////////////////////////
// The stack

void Registers::Push( Oop object )
{
	// Unfortunately the Compiler generate code with an AGI penalty for this by
	// performing the +1 before writing through the new SP, and I can't persuade
	// it to use an instruction with an offset
	Oop* const sp = m_stackPointer;
	sp[ 1 ] = object;
	m_stackPointer = sp + 1;
}

void Registers::PushObject( Ote* object )
{
	Push( ToOop( object ) );
}

void Registers::PushNewObject( Ote* object )
{
	// Note that object is pushed on stack before being added to Zct, this means
	// that on ZCT overflow the reconciliation will work correctly
	PushObject( object );
	ZeroCountTable::Add( object );
}

void Registers::PushNewObject( Oop object )
{
	if( IsIntegerObject( object ) )
		Push( object );
	else
		PushNewObject( FromOop<Ote*>( object ) );
}

void Registers::PushNil()
{
	Push( Oop( Pointers.Nil ) );
}

void Registers::PushBool( BOOL value )
{
	Push( Oop( value == 0 ? Pointers.False : Pointers.True ) );
}

void Registers::PushSmallInteger( SmallInteger value )
{
	Push( IntegerObjectOf( value ) );
}

void Registers::PushUint32( uint32_t value )
{
	PushNewObject( Integer::NewUnsigned32( value ) );
}

void Registers::PushInt32( int32_t value )
{
	PushNewObject( Integer::NewSigned32( value ) );
}

void Registers::PushUintPtr( uintptr_t value )
{
	PushNewObject( Integer::NewUIntPtr( value ) );
}

void Registers::PushIntPtr( intptr_t value )
{
	PushNewObject( Integer::NewIntPtr( value ) );
}

void Registers::PushFloat( double value )
{
	PushNewObject( (Ote*) Float::New( value ) );
}

void Registers::PushHandle( HANDLE handle )
{
	if( handle )
		PushNewObject( (Ote*) ExternalHandle::New( handle ) );
	else
		PushNil();
}

void Registers::PushAnsiString( const char* string )
{
	if( string )
		PushNewObject( (Ote*) AnsiString::New( string ) );
	else
		PushNil();
}

void Registers::Pop( size_t count )
{
	m_stackPointer -= count;
}

Oop Registers::PopTop()
{
	return *m_stackPointer--;
}

Oop Registers::PopAndCountUp()
{
	Oop top = *m_stackPointer--;
	ObjectMemory::CountUp( top );
	return top;
}

void Registers::PushUnknown( Oop object )
{
	Push( object );
	if( !IsIntegerObject( object ) ) {
		Ote* ote = FromOop<Ote*>( object );
		if( ote->m_count == 0 ) {
			assert( !ote->IsFree() );
			ZeroCountTable::Add( ote );
		}
	}
}

void Registers::PushUtf16String( const wchar_t* string )
{
	if( string )
		PushNewObject( (Ote*) Utf16String::New( string ) );
	else
		PushNil();
}

///////////////////////////////////////////////////////////////////////////////
// Frames and processes

void Registers::StoreSuspendedFrame()
{
	ResizeProcess();
	m_pActiveProcess->SetSuspendedFrame( ActiveFrameOop() );
}

void Registers::StoreIpInFrame()
{
	// Are we storing down IP into correct frame, if not registers are corrupt
	ASSERT( m_pMethod == m_pActiveFrame->m_method->m_location );

	// Convert address to an offset
	ptrdiff_t offsetFromBeginningOfByteCodesObject = m_instructionPointer - ObjectMemory::ByteAddressOfObject( m_pMethod->m_byteCodes );
	m_pActiveFrame->SetInstructionPointer( static_cast<SmallInteger>( offsetFromBeginningOfByteCodesObject ) );
}

void Registers::LoadIpFromFrame()
{
	SmallInteger offsetFromBeginningOfByteCodesObject = IntegerValueOf( m_pActiveFrame->m_ip );
	// ASSERT(offsetFromBeginningOfByteCodesObject >= 0 && offsetFromBeginningOfByteCodesObject < 1024);
	m_instructionPointer = ObjectMemory::ByteAddressOfObject( m_pMethod->m_byteCodes ) + offsetFromBeginningOfByteCodesObject;
}

void Registers::StoreSpInFrame()
{
	m_pActiveFrame->m_sp = m_pActiveProcess->IndexOf( m_stackPointer );
}

void Registers::LoadSpFromFrame()
{
	// The stack pointer points at the top item on the stack, in the active
	// process. It is incremented before a new item is pushed. A suspended frame
	// holds it as a stack index.
	m_stackPointer = m_pActiveProcess->SlotAt( m_pActiveFrame->m_sp );
}

void Registers::StoreContextRegisters()
{
	m_pActiveProcess->SaveFp();
	StoreIpInFrame();
	StoreSpInFrame();
}

void Registers::PrepareToSuspendProcess()
{
	StoreSuspendedFrame();
	StoreContextRegisters();
}

void Registers::FetchContextRegisters()
{
	assert( !m_pActiveProcess->IsWaiting() );

	// Set up the correct floating point exception mask
	m_pActiveProcess->RestoreFp();

	// We cache a pointer to the method to speed up accesses to arg count, bytes, etc
	m_pMethod = m_pActiveFrame->m_method->m_location;
	LoadIpFromFrame();
	m_basePointer = m_pActiveProcess->SlotAt( m_pActiveFrame->m_bp );
	LoadSpFromFrame();
}

void Registers::LoadSuspendedFrame()
{
	StackFrame* pNewFrame = m_pActiveProcess->FrameAt( m_pActiveProcess->SuspendedFrame() );
	assert( pNewFrame != m_pActiveFrame );
	m_pActiveFrame = pNewFrame;
}

void Registers::PrepareToResumeProcess()
{
	// First reload the suspended frame
	LoadSuspendedFrame();
	// and load interpreter registers
	FetchContextRegisters();
}

void Registers::NewActiveProcess( ProcessOte* newProcess )
{
	assert( !newProcess->m_location->IsWaiting() );

	// Save down suspend frame into
	PrepareToSuspendProcess();

	// Empties Zct and counts up refs from active process stack in preparation for
	// it being suspended
	ZeroCountTable::Empty( m_stackPointer );

	m_oteActiveProcess = newProcess;
	m_pActiveProcess = newProcess->m_location;
	PrepareToResumeProcess();

	// Count down refs from new process' stack
	ZeroCountTable::Populate( m_stackPointer );
}

void Registers::ResizeProcess()
{
	assert( m_pActiveProcess != NULL );
	size_t words = m_stackPointer - reinterpret_cast<const Oop*>( m_pActiveProcess ) + 1;
	m_oteActiveProcess->SetSize( words * sizeof( Oop ) );
}

///////////////////////////////////////////////////////////////////////////////
// Properties

Oop Registers::ActiveFrameOop()
{
	return m_pActiveProcess->IndexOf( m_pActiveFrame );
}

StackFrame& Registers::ActiveFrame()
{
	return *m_pActiveFrame;
}
