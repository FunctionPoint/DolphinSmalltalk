#pragma once

// AsyncEvents.h: the events that other threads (timers, overlapped calls, the sampler, the GC's finalization) post to
// the interpreter, to be handled on the main thread at its next check (AsyncEvents.cpp): Semaphore signals,
// process interrupts and APCs (asynchronous procedure calls, from overlapped calls), with the lock that guards them
// and the flag the interpreter polls. While interrupts are disabled, notifications go to a second flag instead, and are
// passed on when they are enabled again. The interpreter fires the events (Interpreter::FireAsyncEvents).
// Part of VirtualMachine, which owns it (VirtualMachine::Current().Events()); other
// threads reach it the same way.

#include "Interpreter.h"

class AsyncEvents
{
public:
	AsyncEvents() = default;
	AsyncEvents( const AsyncEvents& ) = delete;
	AsyncEvents& operator=( const AsyncEvents& ) = delete;

	void Initialize();
	void Terminate();

	// Use the image's queue Arrays (Pointers.SignalQueue, Pointers.InterruptQueue), creating them if there are none
	void InitializeQueues();
	// Update the queues after a compacting GC has moved objects
	void OnCompact();

	// The lock around the queues. Other threads must hold it while they touch the queues or Pointers (which a
	// compacting GC changes).
	void Lock();

	void Unlock();

	// Whether events are pending: the flag the interpreter polls
	bool IsPending() const;

	// Flag that events are pending (thread safe). While interrupts are disabled this sets the buffer flag instead.
	void NotifyPending();

	// Set the interpreter's flag directly, so that it checks again (main thread)
	void SetPending();

	// Clear the interpreter's flag, and answer whether it was set (main thread)
	bool TakePending();

	// Disable or enable interrupts (main thread); answers whether they were disabled before
	bool DisableInterrupts( bool disable );

	bool AreInterruptsDisabled() const;

	// Signal a Semaphore at the earliest opportunity. SignalUnlocked must only be used while holding the lock.
	void Signal( SemaphoreOte* semaphore );
	void SignalUnlocked( SemaphoreOte* semaphore );

	// Interrupt a process at the earliest opportunity
	void QueueInterrupt( ProcessOte* process, VmInterrupt interrupt, Oop arg );

	// Taking events off the queues (main thread, holding the lock). NextSignal answers nil when there are none left;
	// the Semaphore keeps the reference count the queue gave it. NextInterrupt answers false when there are none.
	SemaphoreOte* NextSignal();

	bool NextInterrupt( Oop& interrupt, ProcessOte*& process, Oop& arg );

	bool HasInterrupts() const;

	bool HasSignals() const;

	// Queue an APC to the main thread, flagging it as an event. Answers false if it can't be queued.
	bool QueueApc( PAPCFUNC pfnApc, ULONG_PTR closure );
	// The main thread has started to run a queued APC
	void BeginApc();
	// Run the APCs queued to the main thread, if any (main thread)
	void RunQueuedApcs();

	// Wake the main thread if it is idle, waiting for an event
	BOOL SetWakeupEvent();

private:
	static constexpr size_t SignalQueueGrowth = 32, SignalQueueSize = 64;
	static constexpr size_t InterruptQueueGrowth = 8, InterruptQueueSize = 16;

	CRITICAL_SECTION m_lock;
	volatile LONG m_pending = FALSE;			  // Set when interrupts or async signals are pending
	volatile LONG m_pendingWhileDisabled = FALSE; // Ditto, used to buffer when interrupts are off
	volatile LONG* m_pPending = &m_pending;		  // The flag NotifyPending sets: one of the two above
	volatile LONG m_apcsPending = 0;			  // Count of APCs queued for the interpreter thread
	bool m_interruptsDisabled = false;			  // Only accessed by the main thread

	OopQueue<SemaphoreOte*> m_signals;
	OopQueue<Oop> m_interrupts; // Triples: interrupt, process, argument
};
