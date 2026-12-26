/******************************************************************************

	File: ProcessScheduler.cpp

	Description:

	The scheduling of Smalltalk processes (ProcessScheduler.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "GarbageCollector.h"
#include "Interpreter.h"
#include "ProcessScheduler.h"
#include "AsyncEvents.h"
#include "VirtualMachine.h"

// Smalltalk classes
#include "StProcess.h"
#include "StArray.h"

#include "ObjectPrinter.h"

#ifdef _DEBUG
#include "CrashDump.h"
#endif

using namespace St;

ProcessorScheduler* ProcessScheduler::m_pProcessor;
ProcessOte* ProcessScheduler::m_oteNewProcess;

void ProcessScheduler::Initialize()
{
	m_pProcessor = Pointers.Scheduler->m_location;
	m_oteNewProcess = reinterpret_cast<ProcessOte*>( Pointers.Nil.get() );
}

void ProcessScheduler::MarkRoots()
{
	GarbageCollector::MarkRoot( reinterpret_cast<Ote*>( m_oteNewProcess ) );
}

void ProcessScheduler::OnCompact()
{
	GarbageCollector::UpdateOop( m_oteNewProcess );
	ASSERT( m_oteNewProcess->IsNil() || m_oteNewProcess->m_oteClass == Pointers.ClassProcess );
}

#ifdef _DEBUG
void ProcessScheduler::ReincrementReferences()
{
	m_oteNewProcess->CountUp(); // the new process or nil
}
#endif

///////////////////////////////////////////////////////////////////////////////
// Helpers for manipulating linked lists of processes
///////////////////////////////////////////////////////////////////////////////

inline ProcessOte* ProcessScheduler::ResumeFirst( LinkedList* list )
{
	// There are processes waiting on the semaphore - wake the first
	ProcessOte* sleepingProcess = reinterpret_cast<ProcessOte*>( list->RemoveFirst() );

	// May not actually resume it if the process has been terminated
	// or not correctly initialized
	ProcessOte* oteResumed = Resume( sleepingProcess );

	// Remove the extra ref. left when process removed from list which
	// may have prevented it from being garbage collected
	sleepingProcess->CountDown();

	return oteResumed;
}

ProcessOte* ProcessScheduler::ResumeFirst( Semaphore* sem )
{
	assert( sem->m_excessSignals == ZeroPointer );
	ProcessOte* oteProc = ResumeFirst( static_cast<LinkedList*>( sem ) );
	if( oteProc ) {
		// We've successfully acquired the Sempahore, so we may
		// need to set up the Semaphore>>wait return value correctly.

		Process* proc = oteProc->m_location;
		Oop suspFrame = proc->SuspendedFrame();
		if( !IsIntegerObject( suspFrame ) ) {
			Trace() << L"WARNING: Corrupt process resumed " << L"(non-integer suspended frame)" << std::endl;
			return NULL;
		}

		StackFrame* pTopFrame = proc->FrameAt( suspFrame );
		if( pTopFrame->m_sp == ZeroPointer ) {
			Trace() << L"WARNING: Corrupt process resumed " << L"(null stack pointer)" << std::endl;
			return NULL;
		}

		// The VM itself may suspend processes on Semaphores occasssionally,
		// in which case we don't need to set up the Semaphore>>wait return
		// value.
		CompiledMethod* method = pTopFrame->m_method->m_location;
		// HACK: Not happy with this test, which has to catch the cases of where
		// the wait value output parameter needs to be updated. Maybe there is a better
		// way of doing this that doesn't use the output parameter.
		if( method->m_methodClass == Pointers.ClassSemaphore ) {
			Oop* const sp = proc->SlotAt( pTopFrame->m_sp );
			// Value is returned via a value holder at stack top
			Ote* oteRetValHolder = FromOop<Ote*>( *sp );
			if( IsIntegerObject( oteRetValHolder ) || oteRetValHolder->IsBytes() ||
				oteRetValHolder->WordSize() == ObjectHeaderSize ) {
				Trace() << L"WARNING: Corrupt process resumed " << L"(invalid Semaphore>>wait return value holder)" << std::endl;
				return NULL;
			}

			VariantObject* retValHolder = static_cast<VariantObject*>( oteRetValHolder->m_location );
			ObjectMemory::CountDown( retValHolder->m_fields[ 0 ] );
			retValHolder->m_fields[ 0 ] = IntegerObjectOf( WAIT_OBJECT_0 );
		}
	}

	return oteProc;
}

// Synchronously signal a Semaphore. May initiate a context switch if wakes a higher priority process
// AND there are no interrupts pending for the current process
void ProcessScheduler::SignalSemaphore( SemaphoreOte* aSemaphore )
{
	// Signalling a semaphore ALWAYS re-enables interrupts
	VirtualMachine::Current().Events().DisableInterrupts( false );

	if( !IsIntegerObject( aSemaphore ) ) {

		assert( aSemaphore->m_oteClass == Pointers.ClassSemaphore );
		Semaphore* sem = aSemaphore->m_location;

		assert( IsIntegerObject( sem->m_excessSignals ) );

		if( sem->IsEmpty() ) {
			// There are no processes waiting on the semaphore - record the excess signal
			SmallInteger excessSignals = IntegerValueOf( sem->m_excessSignals ) + 1;
#ifdef _DEBUG
			{
				if( ( excessSignals % 1000 ) == 0 )
					CrashDump::TraceStatus( L"signalSemaphore: Very large excess signal count %lld", excessSignals );
			}
#endif

			sem->m_excessSignals = IntegerObjectOf( excessSignals );
		} else {
			ResumeFirst( sem );
		}
	}
}

// N.B. Ref. count of returned Object is one too high to prevent
// deallocation in case the scheduler list is the only reference
// This reference should be removed when appropriate
ProcessOte* ProcessScheduler::WakeHighestPriority()
{
	ProcessorScheduler* scheduler = (ProcessorScheduler*) Pointers.Scheduler->m_location;
	ArrayOte* oteLists = scheduler->m_processLists;
	assert( oteLists->m_oteClass == Pointers.ClassArray );
	size_t highestPriority = oteLists->PointersSize();
	Array* processLists = oteLists->m_location;
	size_t index = highestPriority;
	LinkedList* pProcessList;
	do {
		if( !index ) {
			// We found no processes on any of the Processors ready lists.
			// This is a panic situation, since the VM invariants required that there
			// is always a process ready to run (if not then what should be do), we
			// therefore fire off an interrupt to the last active process, which will
			// interrupt its snooze and hopefully cause some action up in the image which
			// will give us some work to do. This does mean that the code for sending
			// interrupts must cater for the possibility that even the active process
			// may actually be in a wait state when an interrupt is sent to it!
			TraceFormatted( L"WARNING: No processes are Ready to run\n" );
			VmInterrupts::Queue( VmInterrupt::IdlePanic, Oop( VirtualMachine::Current().Events().AreInterruptsDisabled() ? Pointers.False : Pointers.True ) );
			return scheduler->m_activeProcess;
		}
		Ote* oteList = FromOop<Ote*>( processLists->m_elements[ --index ] );
		pProcessList = static_cast<LinkedList*>( oteList->m_location );
	} while( pProcessList->IsEmpty() );
	return reinterpret_cast<ProcessOte*>( pProcessList->RemoveFirst() );
}

// Wake the highest priority process, and initiate a process switch (which will
// actually happen when CheckProcessSwitch() is subsequently called)
// Answers the most hungry process
ProcessOte* ProcessScheduler::Schedule()
{
	assert( !IsNewProcessWaiting() );
	// Old newProcess value about to be deref'd

	// Return from WakeHighestPriority() has elevated ref. count, to prevent
	// process being deleted prematurely so don't need to ref. count assignment
	// to newProcess
	ProcessOte* mostHungry = WakeHighestPriority();

	// We compare against the ACTUAL active process
	ProcessOte* active = Interpreter::ActualActiveProcessPointer();
	if( mostHungry != active ) {
		m_oteNewProcess = mostHungry;
		assert( !m_oteNewProcess->IsNil() && !m_oteNewProcess->IsFree() );
		assert( ObjectMemory::FetchClassOf( ToOop( m_oteNewProcess ) ) == Pointers.ClassProcess );
	} else {
		// Active process not changing
		// MAY need to remove extra ref. to the current active process
		// BUT not here because may not (up to caller to decide)

		// We cannot assert either of these two things, because in fact the
		// active process may have been put to sleep on a Semaphore, and yet
		// there are no other processes available to run (i.e. the idle panic
		// situation), in which case WakeHighestPriority() will have queued
		// an interrupt, and answered the existing active process
		assert( !Interpreter::ActualActiveProcess()->IsWaiting() );
		assert( Interpreter::ActualActiveProcess()->Next()->IsNil() );
	}
	return mostHungry;
}

#ifdef _DEBUG
// Return the priority of the highest priority waiting process
int ProcessScheduler::HighestWaitingPriority()
{
	ProcessorScheduler* scheduler = SchedulerPointer()->m_location;

	assert( scheduler->m_processLists->m_oteClass == Pointers.ClassArray );
	ArrayOte* oteLists = scheduler->m_processLists;
	Array* processLists = oteLists->m_location;

	size_t highestPriority = oteLists->PointersSize();
	size_t index = highestPriority;
	LinkedList* pProcessList;
	do {
		LinkedListOte* oteProcessList = FromOop<LinkedListOte*>( processLists->m_elements[ --index ] );
		pProcessList = oteProcessList->m_location;
	} while( pProcessList->IsEmpty() && index );
	return static_cast<int>( index + 1 );
}
#endif

void ProcessScheduler::MakeReady( ProcessOte* aProcess )
{
	if( aProcess->IsNil() )
		return;

	Process* process = aProcess->m_location;
	assert( !process->IsWaiting() );
	ProcessorScheduler* processor = Scheduler();

	assert( processor->m_processLists->m_oteClass == Pointers.ClassArray );
	Array* processLists = processor->m_processLists->m_location;

	LinkedListOte* oteList = FromOop<LinkedListOte*>( processLists->m_elements[ process->Priority() - 1 ] );
	QueueProcessOn( aProcess, oteList );
}

void ProcessScheduler::QueueProcessOn( ProcessOte* oteProcess, LinkedListOte* oteList )
{
	Process* process = oteProcess->m_location;

	// If this process is already waiting on a list, then things are about to go wrong
	assert( !process->IsWaiting() );
	assert( process->Next()->IsNil() );

	LinkedList* processList = oteList->m_location;
	processList->AddLast( oteProcess );
	// Process has back pointer to list (and therefore inc's its ref. count)
	process->SetSuspendingList( oteList );
}

#pragma auto_inline( off )

// Resume aProcess in place of the current activeProcess, but only if it has a higher priority
// than the current active process. Return aProcess unless it is invalid, in which case return NULL
ProcessOte* ProcessScheduler::Resume( ProcessOte* aProcess )
{
	assert( aProcess != ActiveProcessPointer() );

	// We do not check that the state of the object is valid, so don't mess
	// up the Process objects in the inspector
	assert( ObjectMemory::FetchClassOf( ToOop( aProcess ) ) == Pointers.ClassProcess );
	Process* proc = aProcess->m_location;

	// For the sake of robustness(!) refuse to resume a process which
	// has been terminated, or is not properly initialized
	if( proc->SuspendedFrame() == Oop( Pointers.Nil ) )
		return NULL;

	SmallInteger newPriority = proc->Priority();
	SmallInteger activePriority = 0;
	// It is important that this answer the newProcess if there is one, as it can be called
	// repeatedly during the same primitive, and so must find the newProcess with the highest
	// priority, so we use the ActiveProcessPointer() which returns either the activeProcess
	// or the new activeProcess.
	ProcessOte* activePointer = ActiveProcessPointer();
	if( !activePointer->IsNil() ) {
		assert( ObjectMemory::FetchClassOf( ToOop( activePointer ) ) == Pointers.ClassProcess );
		Process* activeProc = activePointer->m_location;
		activePriority = activeProc->Priority();
	}

	if( newPriority > activePriority ) {
		MakeReady( activePointer );

		// If we are reviving the process which is currently active 'cos we thought
		// we were going to switch away from it but have changed our minds, then we don't
		// need to do the actual process switch 'cos we're already running the correct process
		if( aProcess == Interpreter::ActualActiveProcessPointer() ) {
			assert( m_oteNewProcess == activePointer );
			NilOutPointer( m_oteNewProcess );
		} else
			ObjectMemory::StorePointerWithValue( (Ote*&) m_oteNewProcess, (Ote*) aProcess );

		assert( !proc->IsWaiting() );
	} else {
		// assert(aProcess != Interpreter::ActualActiveProcessPointer());

		// Put aProcess back to sleep as it is the same or lower priority
		// and/or process switches are disabled
		MakeReady( aProcess );
	}

#ifdef _DEBUG
	SmallUinteger newActivePriority = ActiveProcess()->Priority();
	int highestPriorityWaiting = HighestWaitingPriority();
	// assert(newActivePriority >= highestPriorityWaiting);
#endif

	return aProcess; // We resumed something, even if it was the previously active process
}

#ifndef _DEBUG
#pragma auto_inline( on )
#endif

// Yield to avoid starving other processes at the same priority only,
// e.g. if in a very tight loop of short Delays.
BOOL ProcessScheduler::FastYield()
{
	ProcessorScheduler* processor = Scheduler();
	Process* activeProc = Interpreter::ActualActiveProcess();

	SmallInteger activePriority = activeProc->Priority();

	assert( processor->m_processLists->m_oteClass == Pointers.ClassArray );
	ArrayOte* oteLists = processor->m_processLists;
	Array* processLists = oteLists->m_location;

	assert( activePriority >= 1 && activePriority <= static_cast<SmallInteger>( oteLists->PointersSize() ) );

	LinkedListOte* oteList = FromOop<LinkedListOte*>( processLists->m_elements[ activePriority - 1 ] );
	LinkedList* processList = oteList->m_location;
	if( !processList->IsEmpty() ) {
		// There is another process ready to run at the same priority - so give
		// it a chance, even though we're not waiting on the Semaphore
		ProcessOte* oteActive = processor->m_activeProcess;
		assert( ActiveProcessPointer() == oteActive );
		MakeReady( oteActive );
		m_oteNewProcess = processList->RemoveFirst();
		// Interpreter::CheckReferences();
		//  Process switch will occur below
#ifdef _DEBUG
		Trace()
			<< L"Interpreter: Yield from " << oteActive << std::endl
			<< L"  to "
			<< m_oteNewProcess << std::endl;
		Trace().flush();
#endif
		return TRUE; // Yielded
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////////////////////
// Properties

ProcessorScheduler* ProcessScheduler::Scheduler()
{
	return m_pProcessor;
}

SchedulerOte* ProcessScheduler::SchedulerPointer()
{
	return Pointers.Scheduler;
}

ProcessOte* ProcessScheduler::NewProcess()
{
	return m_oteNewProcess;
}

BOOL ProcessScheduler::IsNewProcessWaiting()
{
	return !m_oteNewProcess->IsNil();
}

void ProcessScheduler::ClearNewProcess()
{
	NilOutPointer( m_oteNewProcess );
}

ProcessOte* ProcessScheduler::ActiveProcessPointer()
{
	return IsNewProcessWaiting() ? m_oteNewProcess : Scheduler()->m_activeProcess.get();
}

Process* ProcessScheduler::ActiveProcess()
{
	Process* activeProc = ActiveProcessPointer()->m_location;
	_ASSERTE( activeProc->IsValid() );
	return activeProc;
}
