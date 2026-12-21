/******************************************************************************

	File: StProcess.cpp

	Description:

	The implementation of classes Process, LinkedList and Semaphore
	(StProcess.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "Interpreter.h"
#include "ProcessScheduler.h"
#include "StProcess.h"
#include "ObjectPrinter.h"

using namespace St;

///////////////////////////////////////////////////////////////////////////////
// Process

SmallUinteger Process::IndexOfSp( const Oop* sp ) const
{
	return IntegerValueOf( IndexOf( sp ) );
}

void Process::ResetFp() const
{
	_clearfp();
	// _control87 rather than _controlfp_s, which doesn't allow the denormal
	// exception mask to be changed: it is masked by default, but can be
	// changed for experimentation and testing. SSE has no precision or
	// infinity control, so those bits of the process's control word are
	// ignored.
	_control87( FpControl(), _MCW_DN | _MCW_EM | _MCW_RC );
}

void Process::RestoreFp() const
{
	VirtualObjectHeader* header = Header();
	if( !header->FxRestore() )
		ResetFp();
}

void Process::SaveFp()
{
	Header()->FxSave();
}

void Process::ClearList()
{
	NilOutPointer( m_myList );
}

void Process::BasicClearNext()
{
	m_nextLink = reinterpret_cast<ProcessOte*>( Pointers.Nil.get() );
}

void Process::ClearSuspendedFrame()
{
	assert( IsIntegerObject( m_suspendedFrame ) || m_suspendedFrame == (Oop) Pointers.Nil );
	m_suspendedFrame = ToOop( Pointers.Nil );
}

void Process::IncrementCallbackDepth()
{
	assert( IsIntegerObject( m_callbackDepth ) );
	m_callbackDepth += 2; // increase callback depth
}

void Process::DecrementCallbackDepth()
{
	assert( IsIntegerObject( m_callbackDepth ) && m_callbackDepth > ZeroPointer );
	m_callbackDepth -= 2;
	if( m_callbackDepth <= 0 )
		m_callbackDepth = ZeroPointer;
}

void Process::NewOverlapSemaphore()
{
	ObjectMemory::StorePointerWithValue( *reinterpret_cast<Oop*>( &m_waitOverlap ), reinterpret_cast<Ote*>( Semaphore::New() ) );
}

void Process::ClearOverlappedCall()
{
	m_thread = ToOop( Pointers.Nil );
	Header()->m_overlappedCall = nullptr;
}

void Process::PostLoadFix( ProcessOte* oteThis )
{
	// An overlapped call that was running when the image was saved is gone, and
	// with it its reference to the process
	if( m_thread != ToOop( Pointers.Nil ) ) {
		ClearOverlappedCall();
		oteThis->CountDown();
	}

	// So are the callbacks
	m_callbackDepth = ZeroPointer;

	// Patch any badly created or corrupted processes
	if( !IsIntegerObject( m_fpControl ) )
		m_fpControl = IntegerObjectOf( _DN_SAVE | _RC_NEAR | _EM_INEXACT | _EM_UNDERFLOW | _EM_OVERFLOW | _EM_DENORMAL );

	// Check that each frame is in the stack, below the one it called
	const SmallInteger slots = static_cast<SmallInteger>( StackSize( oteThis ) );
	SmallInteger limit = slots - static_cast<SmallInteger>( sizeof( StackFrame ) / sizeof( Oop ) ) + 1;
	Oop* pFrameIndex = &m_suspendedFrame;
	while( IsIntegerObject( *pFrameIndex ) && *pFrameIndex != ZeroPointer ) {
		const SmallInteger index = IntegerValueOf( *pFrameIndex );
		if( index < 1 || index > limit ) {
			TraceFormatted( L"Warning: Process at %p has corrupt frame index %lld which will be nilled\n", this, static_cast<int64_t>( index ) );
			*pFrameIndex = Oop( Pointers.Nil );
			break;
		}
		StackFrame* pFrame = FrameAt( *pFrameIndex );
		ASSERT( IsIntegerObject( pFrame->m_bp ) && IntegerValueOf( pFrame->m_bp ) > 1 && IntegerValueOf( pFrame->m_bp ) <= index );
		ASSERT( IsIntegerObject( pFrame->m_sp ) && IntegerValueOf( pFrame->m_sp ) <= slots );
		limit = index - 1;
		pFrameIndex = &pFrame->m_caller;
	}

	if( IsIntegerObject( m_suspendedFrame ) && m_suspendedFrame != ZeroPointer ) {
		// The size of the process should exactly correspond with that required to
		// hold up to the SP of the suspended frame
		const Oop* sp = SlotAt( FrameAt( m_suspendedFrame )->m_sp );
		const size_t size = reinterpret_cast<const uint8_t*>( sp + 1 ) - reinterpret_cast<const uint8_t*>( this );
		if( size < oteThis->Size() ) {
			TRACE( L"WARNING: Resizing process %p from %zu to %zu\n", oteThis, oteThis->Size(), size );
			oteThis->SetSize( size );
		}
	}
	// else its dead or not started yet
}

#ifdef _DEBUG
bool Process::IsValid()
{
	return true;
}
#endif

SmallUinteger Process::StackSize( ProcessOte* oteMe )
{
	return static_cast<SmallUinteger>( ( oteMe->Size() - offsetof( Process, m_stack[ 0 ] ) ) / sizeof( Oop ) );
}

VirtualObjectHeader* Process::Header() const
{
	return reinterpret_cast<VirtualObjectHeader*>( const_cast<Process*>( this ) ) - 1;
}

Oop Process::Name() const
{
	return ToOop( m_name );
}

bool Process::IsWaiting() const
{
	return !m_myList->IsNil();
}

bool Process::IsWaitingOn( const LinkedListOte* oteList ) const
{
	return m_myList == oteList;
}

bool Process::IsReady() const
{
	return !m_myList->IsNil() && !ObjectMemory::IsKindOf( ToOop( m_myList ), Pointers.ClassSemaphore );
}

LinkedListOte* Process::SuspendingList() const
{
	return m_myList;
}

void Process::SetSuspendingList( LinkedListOte* oteList )
{
	assert( m_myList->IsNil() );
	oteList->CountUp();
	m_myList = oteList;
}

ProcessOte* Process::Next() const
{
	return m_nextLink;
}

void Process::BasicSetNext( ProcessOte* oteNext )
{
	m_nextLink = oteNext;
}

void Process::SetNext( ProcessOte* oteNext )
{
	ObjectMemory::StorePointerWithValue( m_nextLink, oteNext );
}

Oop Process::SuspendedFrame() const
{
	return m_suspendedFrame;
}

void Process::SetSuspendedFrame( Oop intPointer )
{
	assert( IsIntegerObject( intPointer ) );
	m_suspendedFrame = intPointer;
}

unsigned int Process::FpControl() const
{
	ASSERT( IsIntegerObject( m_fpControl ) );
	return static_cast<unsigned int>( IntegerValueOf( m_fpControl ) );
}

SmallUinteger Process::Priority() const
{
	assert( IsIntegerObject( m_priority ) );
	return IntegerValueOf( m_priority );
}

void Process::SetPriority( SmallUinteger priority )
{
	m_priority = IntegerObjectOf( priority );
}

SmallUinteger Process::CallbackDepth() const
{
	return IntegerValueOf( m_callbackDepth );
}

OverlappedCall* Process::GetOverlappedCall() const
{
	return Header()->m_overlappedCall;
}

void Process::SetOverlappedCall( OverlappedCall* call )
{
	assert( call != nullptr );
	Header()->m_overlappedCall = call;
	ObjectMemory::StorePointerWithUnrefCntdValue( m_thread, OnePointer );
}

SemaphoreOte* Process::OverlapSemaphore() const
{
	return m_waitOverlap;
}

///////////////////////////////////////////////////////////////////////////////
// LinkedList

// N.B. On return ref. count of return object will be one too high - this
// is to prevent it being prematurely deleted if the only object
// referencing it was aLinkedList - so callers must be careful to reduce
// the reference count at the appropriate time (or leave the object to
// be garbage collected - when we implement that)
ProcessOte* LinkedList::RemoveFirst()
{
	assert( !IsEmpty() );
	ProcessOte* removedLink = m_firstLink;
	Process* link = removedLink->m_location;
	if( removedLink == m_lastLink ) {
		// Removed last link in list - set the pointers of the linked list to nil
		// to signify empty
		// We don't reduce ref. count for first link in case we are only reference
		m_firstLink = reinterpret_cast<ProcessOte*>( Pointers.Nil.get() );
		m_lastLink->CountDown();
		m_lastLink = reinterpret_cast<ProcessOte*>( Pointers.Nil.get() );

		// If removing last link, then shouldn't need to nil the next link pointer
		assert( link->Next()->IsNil() );
	} else {
		// Overall ref. count of next link remains the same
		m_firstLink = link->Next();
		link->BasicClearNext();
	}

	link->ClearList();
	return removedLink;
}

// Add link to end of list
void LinkedList::AddLast( ProcessOte* aLink )
{
	if( IsEmpty() ) {
		// Incs the ref. count on aLink (current value is nil)
		ObjectMemory::StorePointerWithValue( m_firstLink, aLink );
	} else {
		Process* lastLink = m_lastLink->m_location;
		assert( lastLink->Next()->IsNil() );
		lastLink->SetNext( aLink );
		// We add to the end of the list, so the current end of the list loses
		// a reference from the list
	}
	ObjectMemory::StorePointerWithValue( m_lastLink, aLink );
}

// Ref. count of removed (and returned) link will be one too high
ProcessOte* LinkedList::Remove( ProcessOte* aLink )
{
	ProcessOte* currLink = m_firstLink;
	ProcessOte* nil = reinterpret_cast<ProcessOte*>( Pointers.Nil.get() );
	ProcessOte* prevLink = nil;

	while( currLink != aLink ) {
		if( currLink == nil )
			return nil; // Not found, jump out
		prevLink = currLink;
		Process* link = currLink->m_location;
		currLink = link->Next();
	}

	ProcessOte* nextLink = currLink->m_location->Next();
	// Previous link/firstLink must point at removed links nextLink.
	// Don't lose ref here in case cause Link to be destroyed
	// Ref. count of nextLink remains the same
	if( aLink == m_firstLink )
		// Removed first item in list
		m_firstLink = nextLink;
	else
		prevLink->m_location->BasicSetNext( nextLink );

	// Nil out the nextLink pointer of the removed link (ref. count remains same overall)
	currLink->m_location->BasicClearNext();

	// May have removed last link in list
	if( aLink == m_lastLink ) {
		// We DO remove the ref. from lists lastLink pointer
		ObjectMemory::StorePointerWithValue( m_lastLink, prevLink );
	}

	Process* proc = aLink->m_location;

	// Remove the back pointer
	proc->ClearList();

	assert( proc->Next()->IsNil() );
	return aLink;
}

bool LinkedList::IsEmpty()
{
	return m_firstLink->IsNil();
}

///////////////////////////////////////////////////////////////////////////////
// Semaphore

// Answer a new Semaphore, with the specified number of initial signals
SemaphoreOte* Semaphore::New( SmallInteger sigs )
{
	SemaphoreOte* oteSem = reinterpret_cast<SemaphoreOte*>( ObjectMemory::NewPointerObject( Pointers.ClassSemaphore ) );
	Semaphore* sem = oteSem->m_location;
	sem->m_excessSignals = IntegerObjectOf( sigs );
	return oteSem;
}

DWORD Semaphore::Wait( SemaphoreOte* oteThis, ProcessOte* oteProcess, int timeout )
{
	if( !IsIntegerObject( m_excessSignals ) ) {
		// Semaphore has bad format - force to 0
		m_excessSignals = ZeroPointer;
	}

	SmallInteger excessSignals = IntegerValueOf( m_excessSignals );

	DWORD dwAnswer;
	if( excessSignals > 0 ) {
		m_excessSignals -= 2;
		// Use this as a pre-emption point, even if Semaphore does not block
		// the process
		ProcessScheduler::FastYield();
		dwAnswer = WAIT_OBJECT_0;
	} else if( timeout == INFINITE ) {
		ProcessScheduler::QueueProcessOn( oteProcess, reinterpret_cast<LinkedListOte*>( oteThis ) );
		if( ProcessScheduler::Schedule() == oteProcess )
			Trace() << L"WARNING: Interrupted wait of " << oteProcess << L" on " << reinterpret_cast<const Ote*>( oteThis ) << std::endl;
		// Semaphore not available yet, so if interrupted in the meantime the
		// return value holder will contain the "interrupted" value
		dwAnswer = WAIT_IO_COMPLETION;
	} else {
		assert( timeout == 0 );
		dwAnswer = WAIT_TIMEOUT;
	}
	return dwAnswer;
}

///////////////////////////////////////////////////////////////////////////////
// ProcessorScheduler

#ifdef _DEBUG
bool ProcessorScheduler::IsValid()
{
	return true;
}
#endif
