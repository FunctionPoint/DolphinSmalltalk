// AsyncEvents.cpp: the events other threads post to the interpreter (AsyncEvents.h)

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "Interpreter.h"
#include "AsyncEvents.h"

#include "StArray.h"

using namespace St;

bool AsyncEvents::DisableInterrupts( bool disable )
{
	assert( GetCurrentThreadId() == Interpreter::MainThreadId() );

	// Note that the interrupts flag is only every accessed by the main interpreter thread,
	// and hence there is no need for interlocked operations here
	bool wasDisabled = m_interruptsDisabled;
	if( wasDisabled != disable ) {
		m_interruptsDisabled = disable;
		if( disable ) {
			// While interrupts are disabled we must not set the normal async. pending
			// flag, but must instead buffer attempts to set it so that we can process
			// the events when interrupts are re-enabled. We achieve this by using
			// indirection and two flags, one for use when interrupts are disabled, and
			// the normal flag. Only the normal flag is ever tested by the interpreter,
			// but the normal flag, or the buffer flag, may be set depending on whether
			// interrupts are on or off.

			// First switch over to the buffer
			InterlockedExchangePointer( (PVOID*) ( &m_pPending ), (PVOID) ( &m_pendingWhileDisabled ) );

			// We must clear the async. pending flag, but if currently set we save that
			if( InterlockedExchange( &m_pending, FALSE ) )
				InterlockedExchange( &m_pendingWhileDisabled, TRUE );

			// At this point the buffer should have the same value as the async. pending flag
			// (unless the latter was false, and some thread has notified of pending async
			// events since the buffer was switched in). Anyone thread NotifyPending() will
			// set the value of the buffer, not the async pending flag
		} else {
			// If interrupts are re-enabled, then we need to be sure we pick up any
			// async events that were queue'd when the interrupts were off
			ASSERT( m_pPending == &m_pendingWhileDisabled );

			// First switch back to using the normal flag...
			InterlockedExchangePointer( (PVOID*) &m_pPending, (PVOID) ( &m_pending ) );
			// ... but if the async. events occurred while interrupts were disabled, make sure these are noticed
			if( InterlockedExchange( &m_pendingWhileDisabled, FALSE ) )
				InterlockedExchange( &m_pending, TRUE );
		}
	}
	return wasDisabled;
}

void AsyncEvents::SignalUnlocked( SemaphoreOte* semaphore )
{
	NotifyPending();
	m_signals.Push( semaphore );
}

void AsyncEvents::Signal( SemaphoreOte* semaphore )
{
	// If we've multiple threads (e.g. timer thread), need to serialize access to the async. signals data structure
	Lock();
	SignalUnlocked( semaphore );
	Unlock();
}

void AsyncEvents::QueueInterrupt( ProcessOte* process, VmInterrupt interrupt, Oop arg )
{
	Lock();
	NotifyPending();
	m_interrupts.Push( static_cast<SmallInteger>( interrupt ) );
	m_interrupts.Push( ToOop( process ) );
	m_interrupts.Push( arg );
	Unlock();
}

bool AsyncEvents::NextInterrupt( Oop& interrupt, ProcessOte*& process, Oop& arg )
{
	interrupt = m_interrupts.Pop();
	if( interrupt == Oop( Pointers.Nil ) )
		return false;
	process = FromOop<ProcessOte*>( m_interrupts.Pop() );
	arg = m_interrupts.Pop();
	return true;
}

bool AsyncEvents::QueueApc( PAPCFUNC pfnApc, ULONG_PTR closure )
{
	HANDLE hMain = Interpreter::MainThreadHandle();
	if( hMain && ::QueueUserAPC( pfnApc, hMain, closure ) ) {
		InterlockedIncrement( &m_apcsPending );

		// The async pending flag is modified in a thread safe manner
		NotifyPending();

		// Wake the main thread in case it is idle. (This was only meant for Windows 9x, but the flag for that was
		// never set, so the wakeup was always signalled.)
		SetWakeupEvent();

		return true;
	} else
		return false;
}

void AsyncEvents::BeginApc()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );
	InterlockedDecrement( &m_apcsPending );
}

void AsyncEvents::RunQueuedApcs()
{
	if( m_apcsPending <= 0 )
		return;

	// N.B. Watch out SleepEx() relinquishes the timeslice even if the timeout is 0. This caused
	// the CPU hog slow-down problem in D3 and 4. However in D5 the interrupt handling &c is revised
	// so that this is only called if APCs have really queued. In D3 and D4 this was called every
	// time interrupts were re-enabled, and because of the way the InputState handle table is protected
	// by disabling/re-enabling interrupts instead of using a Mutex, the result was that Dolphin would
	// only process a single Windows message at a time if the CPU was being hogged by another process.
	SleepEx( 0, TRUE );

	// This doesn't seem to relinquish the timeslice, but is considerably slower, and therefore more
	// expensive to use in the normal case.
	// WaitForSingleObjectEx(ExternalHandle::Value(Pointers.WakeupEvent.get()), 0, TRUE);
}

void AsyncEvents::OnCompact()
{
	m_signals.OnCompact();
	m_interrupts.OnCompact();
}

void AsyncEvents::Initialize()
{
	m_interruptsDisabled = false;
	InitializeCriticalSection( &m_lock );
}

void AsyncEvents::InitializeQueues()
{
	if( _Pointers.SignalQueue->IsNil() )
		_Pointers.SignalQueue = Array::New( SignalQueueSize );
	ASSERT( _Pointers.SignalQueue->m_oteClass == _Pointers.ClassArray );
	m_signals.UseBuffer( _Pointers.SignalQueue, SignalQueueGrowth, true );

	if( _Pointers.InterruptQueue->IsNil() )
		_Pointers.InterruptQueue = Array::New( InterruptQueueSize );
	ASSERT( _Pointers.InterruptQueue->m_oteClass == _Pointers.ClassArray );
	m_interrupts.UseBuffer( _Pointers.InterruptQueue, InterruptQueueGrowth, false );
}

void AsyncEvents::Terminate()
{
	::DeleteCriticalSection( &m_lock );
}

void AsyncEvents::Lock()
{
	::EnterCriticalSection( &m_lock );
}

void AsyncEvents::Unlock()
{
	::LeaveCriticalSection( &m_lock );
}

bool AsyncEvents::IsPending() const
{
	return m_pending != 0;
}

void AsyncEvents::NotifyPending()
{
	InterlockedExchange( m_pPending, TRUE );
}

void AsyncEvents::SetPending()
{
	InterlockedExchange( &m_pending, TRUE );
}

bool AsyncEvents::TakePending()
{
	return InterlockedExchange( &m_pending, FALSE ) != 0;
}

bool AsyncEvents::AreInterruptsDisabled() const
{
	return m_interruptsDisabled;
}

SemaphoreOte* AsyncEvents::NextSignal()
{
	return m_signals.Pop();
}

bool AsyncEvents::HasInterrupts() const
{
	return !m_interrupts.IsEmpty();
}

bool AsyncEvents::HasSignals() const
{
	return !m_signals.IsEmpty();
}

BOOL AsyncEvents::SetWakeupEvent()
{
	return ::SetEvent( ExternalHandle::Value( Pointers.WakeupEvent.get() ) );
}
