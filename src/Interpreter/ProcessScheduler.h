#pragma once

// ProcessScheduler.h: the scheduling of Smalltalk processes
// (ProcessScheduler.cpp). It decides which process runs: it keeps the ready
// lists of the image's ProcessorScheduler (one per priority) and the lists
// that processes wait on (Semaphores), wakes the waiting processes by
// priority, and holds the process chosen to run next, the new process, until
// the interpreter switches to it (Interpreter::CheckProcessSwitch). It never
// touches the interpreter's registers: the context switch itself, and the
// interrupts sent to a process, are the interpreter's.
//
// The running process is the actual active process (the interpreter's
// register). While a new process is waiting, the active process is that new
// process, which is the one the next scheduling decision compares against.

#include "OteTypes.h"

class ProcessScheduler
{
public:
	// Find the image's ProcessorScheduler; no new process is waiting
	static void Initialize();

	///////////////////////////////////////////////////////////////////////////
	// Scheduling. None of these switches processes: the ones that may choose
	// a new process leave it waiting for Interpreter::CheckProcessSwitch.

	// Put a process at the back of the ready list of its priority (nothing
	// for nil)
	static void MakeReady( ProcessOte* oteProcess );

	// Put a process at the back of a list (a ready list or a Semaphore), and
	// make the list its suspending list
	static void QueueProcessOn( ProcessOte* oteProcess, LinkedListOte* oteList );

	// Take the highest priority ready process off its list, and make it the
	// new process if it isn't the actual active process. Answers it, with its
	// reference count one too high, which the caller removes when it is the
	// actual active process.
	static ProcessOte* Schedule();

	// Make a process the new process if its priority is higher than the
	// active process's (which goes back to its ready list), else put it on its
	// ready list. Answers the process, or nullptr if it was terminated or was
	// never started.
	static ProcessOte* Resume( ProcessOte* oteProcess );

	// Resume the first process waiting on a Semaphore, which must have some,
	// and set the result of its Semaphore>>wait. Answers the process, or
	// nullptr if it couldn't be resumed.
	static ProcessOte* ResumeFirst( St::Semaphore* sem );

	// Signal a Semaphore: resume its first waiting process, or record an
	// excess signal if it has none. Re-enables interrupts.
	static void SignalSemaphore( SemaphoreOte* oteSemaphore );

	// Give another ready process of the active process's priority a turn,
	// making it the new process. Answers whether there was one.
	static BOOL FastYield();

	///////////////////////////////////////////////////////////////////////////
	// The garbage collector's roots: the new process, which nothing else may
	// reference

	static void MarkRoots();
	static void OnCompact();
#ifdef _DEBUG
	static void ReincrementReferences();
#endif

	///////////////////////////////////////////////////////////////////////////
	// Properties

	// The image's ProcessorScheduler
	static St::ProcessorScheduler* Scheduler();
	static SchedulerOte* SchedulerPointer();

	// The process chosen to run next, or nil
	static ProcessOte* NewProcess();
	static BOOL IsNewProcessWaiting();
	// No process is waiting to run next (removes the new process's reference)
	static void ClearNewProcess();

	// The active process: the new process if one is waiting, else the actual
	// active process
	static ProcessOte* ActiveProcessPointer();
	static St::Process* ActiveProcess();

private:
	// Take the first process off the highest priority ready list that has one
	static ProcessOte* WakeHighestPriority();
	static ProcessOte* ResumeFirst( St::LinkedList* list );

#ifdef _DEBUG
	// The highest priority of the ready processes
	static int HighestWaitingPriority();
#endif

	static St::ProcessorScheduler* m_pProcessor;
	// Counted: the new process may be referenced from nowhere else
	static ProcessOte* m_oteNewProcess;
};
