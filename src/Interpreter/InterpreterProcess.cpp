/******************************************************************************

	File: InterpreterProcess.cpp

	Description:

	Implementation of the Interpreter class' Process/Semaphore related methods

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "Interpreter.h"
#include "AsyncEvents.h"
#include "VirtualMachine.h"
#include "ProcessScheduler.h"
#include "OverlappedCall.h"

// Smalltalk classes
#include "StProcess.h"
#include "StArray.h"

#include "ObjectPrinter.h"

#ifdef _DEBUG
#include "StBehavior.h"
#include "CrashDump.h"
#endif

using namespace St;

/******************************************************************************

	Switching Contexts

	N.B. InterpreterBytecodeLoop.cpp also contains context switching code in the routines
	for activating new methods, and for returning from contexts. These
	must be kept in sync. These routines are used by the process switching
	code and by the image loading/saving code.

******************************************************************************/

///////////////////////////////////////////////////////////////////////////////
// Process/Semaphore Primitives and Helpers
///////////////////////////////////////////////////////////////////////////////

void Interpreter::ResizeActiveProcess()
{
#ifdef _DEBUG
	// In debug build, this might get called before the interpreter registers have been initialized
	// if a reference count error is detected when loading the image
	if( m_registers.m_pActiveProcess != NULL )
#endif
		m_registers.ResizeProcess();
}

// This method is invoked when Smalltalk is first started up, and finds the
// initial stack frame from that suspended in the previously active process
StackFrame* Interpreter::FirstFrame()
{
	ProcessOte* otePreSnapshotProc = ProcessScheduler::Scheduler()->m_activeProcess;

	m_registers.m_oteActiveProcess = otePreSnapshotProc;
	m_registers.m_pActiveProcess = otePreSnapshotProc->m_location;

	Oop suspFrame = ActualActiveProcess()->SuspendedFrame();
	assert( suspFrame != Oop( Pointers.Nil ) );
	return ActualActiveProcess()->FrameAt( suspFrame );
}

void Interpreter::YieldActiveProcess()
{
	assert( !VirtualMachine::Current().Events().AreInterruptsDisabled() );

	// Sleep will place active process on a list, increasing the ref. count
	ProcessOte* active = ProcessScheduler::ActiveProcessPointer();
	ProcessScheduler::MakeReady( active );
	// Schedule may remove active process from a list again, but does not reduce the ref. count
	if( ProcessScheduler::Schedule() == active )
		active->CountDown();
	CheckProcessSwitch();
}

// Synchronously interrupt the current active process
void Interpreter::SendVmInterrupt( VmInterrupt nInterrupt, Oop argPointer )
{
	SendVmInterrupt( ActualActiveProcessPointer(), nInterrupt, argPointer );
}

// Synchronously send interrupt to a process (in the context of the current active process, which
// is not necessarily processPointer). The correct way to send an interrupt is to use asynchronousInterrupt()
// which the VM will send as soon as possible
void Interpreter::SendVmInterrupt( ProcessOte* interruptedProcess, VmInterrupt nInterrupt, Oop argPointer )
{
	/**************************************************************************
		There are four scenarios to consider:
		1)  Deliver an interrupt to the actual active process with no process
			switch pending.
		2)	Deliver an interrupt to the actual active process with a process
			switch pending.
		3)	Deliver an interrupt to the new process for which a switch is pending
		4)	Deliver an interrupt to any other process with no switch pending
		5)	Deliver an interrupt to any other process with a switch pending

	When a new process is pending, ProcessScheduler::MakeReady() will have been called on
	the actual active process, and it will therefore have been placed on the
	back of the ready list at it's priority. This means we may need to reactivate
	it and put the pending process back to sleep (scenario 2)
	**************************************************************************/

	// ProcessScheduler::ActiveProcessPointer() will return either the newProcess OR the actual active process
	// depending on the value of newProcess. The reason we don't check for the ACTUAL active
	// process is that we must put the new process back to sleep. This may mean be call
	// SwitchTo() to perform a NOP switch to the actual active process on rare occassions
	// (i.e. when an interrupt coincides with a pending process switch). This is OK because
	// SwitchTo() can handle this situation.
	ProcessOte* activeProcess = ActualActiveProcessPointer();
	Oop oopListArg;
	Process* interruptedProc = interruptedProcess->m_location;
	if( activeProcess != interruptedProcess ) {
		// We are sending an interrupt to a process which is not actually running at the moment.
		// It may be the process scheduled to run next, but to which a context switch has not
		// actually occurred (Scenario 3), or it may be some other process (Scenario 4)

		// If the process has terminated (or is pending termination), we mustn't deliver
		// any more interrupts to it
		if( interruptedProc->SuspendedFrame() == Oop( Pointers.Nil ) ||
			interruptedProc->IsWaitingOn( reinterpret_cast<LinkedListOte*>( ( ProcessScheduler::Scheduler()->m_pendingTerms ).get() ) ) ) {
			Trace() << L"Ignored interrupt " << IntegerValueOf( static_cast<Oop>( nInterrupt ) ) << L" to terminated process " << interruptedProcess << std::endl;
			return;
		}

		if( ProcessScheduler::IsNewProcessWaiting() ) {
			assert( !ProcessScheduler::NewProcess()->m_location->IsWaiting() );

			// Could be Scenario 3 or 5
			if( ProcessScheduler::NewProcess() == interruptedProcess )
				// Scenario 3: Interrupt delivered to new pending process
				;
			else
				// Scenario 5; New process waiting, but another non-active process interrupted
				ProcessScheduler::MakeReady( ProcessScheduler::NewProcess() );

			ProcessScheduler::ClearNewProcess();
		} else
			// Scenario 4: Interrupted process other than active, no switch pending
			ProcessScheduler::MakeReady( activeProcess );

		LinkedListOte* oteList = interruptedProc->SuspendingList();
		// Now we need to remove the interrupted process from any suspendingList and remember that list
		if( !oteList->IsNil() ) {
			// On return from interrupt want to requeue to this list

			// ** N.B. If the Process is actually uncollected garbage, then it is possible
			// that it holds the only reference to the list (Semaphore) on which it is waiting
			// so we have to be careful to make sure the Semaphore's ref. count does not
			// drop to zero (causing it to be added to the ZCT when the process is removed from
			// its list since removing the process from the lists nils out its m_myList variable),
			// therefore we count up the list now, and then remove the reference again after we have
			// pushed it onto the stack. This is to avoid any danger of a ZCT reconciliation before
			// we have switched processes. This situation can arise when a Process waiting on
			// a Semaphore is finalized, since there must be no other refs to Process or
			// Semaphore.
			oteList->CountUp();

			oopListArg = ToOop( oteList );

			// If we interrupt a process in an overlapped call, we must suspend it until
			// return from interrupt.
			// interruptedProc->SuspendOverlappedCall();

			// The process is waiting on a list (i.e. its not just suspended)
			// so we'll remove it from that list, and
			LinkedList* suspendingList = oteList->m_location;
			// The removed link has an artificially raised ref. count to prevent
			// it going away should it be needed (removeLinkFromList can return nil)
			suspendingList->Remove( interruptedProcess );
			// Now we switch to the interrupted process regardless of priorities
			// There may be no switch if a new process was waiting to start when the interrupt
			// got delivered (the new process was put back to sleep above)
			SwitchTo( interruptedProcess );
			interruptedProcess->CountDown();
			assert( !interruptedProcess->IsFree() );
		} else {
			// The process is suspended/pending, not waiting/ready on a list
			// SmallInteger Zero is used as a special cookie passed to the
			// interrupt return primitive so that it knows that the process returning
			// from an interrupt should be suspended.
			oopListArg = ZeroPointer;
			SwitchTo( interruptedProcess );
		}
	} else {
		// Interrupt sent to active process (Scenario 1), perhaps with new process waiting (Scenario 2)
		if( ProcessScheduler::IsNewProcessWaiting() ) {
			// Scenario 1: New process waiting, active process interrupted
			assert( !ProcessScheduler::NewProcess()->m_location->IsWaiting() );

			// Must put new process back to sleep
			ProcessScheduler::MakeReady( ProcessScheduler::NewProcess() );
			ProcessScheduler::ClearNewProcess();
		}

		// Save down the active frame, since a number of interrupts will access the stack
		m_registers.StoreSuspendedFrame();

		Process* interruptedProc = interruptedProcess->m_location;
		LinkedListOte* oteList = interruptedProc->SuspendingList();

		oopListArg = ToOop( oteList );

		if( !oteList->IsNil() ) {
			// See ** above for explanation of why we count up here rather than when
			// list pushed onto the stack as argument
			oteList->CountUp();

			LinkedList* suspendingList = oteList->m_location;
			// The removed link has an artificially raised ref. count to prevent
			// it going away should it be needed (removeLinkFromList can return nil)
			( suspendingList->Remove( interruptedProcess ) )->CountDown();
			assert( !interruptedProcess->IsFree() );
		}
	}

	// The process to which we are delivering the interrupt must be active or we will end up delivering
	// to the wrong process (a rare bug prior to 6.03 that occurred when an interrupt was scheduled for
	// delivery to the new process pending to run)
	assert( ActualActiveProcess() == interruptedProc );
	assert( !ActualActiveProcess()->IsWaiting() );
	assert( ActualActiveProcess()->Next()->IsNil() );

	m_registers.PushObject( reinterpret_cast<Ote*>( Pointers.Scheduler.get() ) );
	m_registers.Push( m_registers.ActiveFrameOop() );

	m_registers.Push( oopListArg );
	ObjectMemory::CountDown( oopListArg );
	m_registers.Push( static_cast<Oop>( nInterrupt ) );
	m_registers.Push( argPointer ); // Arg from the interrupt queue
	// Can now remove the ref. to the arg, possibly causing its addition to the Zct
	ObjectMemory::CountDown( argPointer );
	VirtualMachine::Current().Events().DisableInterrupts( true );
	SendSelectorArgumentCount( Pointers.vmiSelector, 4 );
}

// Perform a pending process switch to the argument Process (the current active Processes state is saved
// and the machine registers set up for the new process)
// Note that SwitchTo() must be able to handle the case where the process to be switched to is the
// same as the one currently running.
void Interpreter::SwitchTo( ProcessOte* oteProcess )
{
	assert( ObjectMemory::FetchClassOf( ToOop( oteProcess ) ) == Pointers.ClassProcess );

	ProcessOte* oteOldActive = ActualActiveProcessPointer();
	Process* newActive = oteProcess->m_location;
	if( oteProcess != oteOldActive ) {
#ifdef _DEBUG
		{
			assert( !newActive->IsWaiting() );
			assert( newActive->Next()->IsNil() );

			if( abs( ExecutionTrace::Level() ) > 0 ) {
				static int processSwitches = 0;

				Process* active = ActualActiveProcess();
				Trace()
					<< std::endl
					<< ++processSwitches << L": Switching from " << oteOldActive << " to " << oteProcess;
				Trace()
					<< L"\t(from " << LPVOID( oteOldActive ) << L'/' << &active
					<< L" to " << LPVOID( oteProcess ) << L'/' << &newActive << L')' << std::endl
					<< std::endl;
			}
		}
#endif

		// Important to get the real active process here
		ObjectMemory::StorePointerWithValue( ProcessScheduler::Scheduler()->m_activeProcess, oteProcess );
		m_registers.NewActiveProcess( oteProcess );

		// When we return to the byte code loop, we'll continue with the new contexts previously
		// suspended context
#ifdef _DEBUG
		StackFrame* frame = ActiveFrame();
		assert( frame->m_sp != Oop( Pointers.Nil ) && frame->m_sp != ZeroPointer );
#endif
	} else {
		Trace() << L"Attempted switch to active process" << std::endl;
		// CrashDump::Request( L"Attempted switch to active process" );
	}

	OverlappedCallPtr pOverlapped( newActive->GetOverlappedCall() );
	if( pOverlapped )
		pOverlapped->OnActivateProcess();

	assert( !newActive->IsWaiting() );
	assert( newActive->Next()->IsNil() );
}

// Fire (i.e. actually process) any pending async events
// Expects to be called with interrupts enabled
// Answers whether an interrupt was sent
BOOL Interpreter::FireAsyncEvents()
{
	assert( !VirtualMachine::Current().Events().AreInterruptsDisabled() );

	if( m_bStepping ) {
		m_bStepping = false;
		VmInterrupts::Queue( VmInterrupt::SingleStep, m_registers.ActiveFrameOop() );
	}

	// Indicates interrupt was fired
	BOOL bInterrupted = FALSE;

	if( VirtualMachine::Current().Events().TakePending() ) {
		VirtualMachine::Current().Events().Lock();

		// First let any overlapped calls complete (requires processing return value in main thread)
		VirtualMachine::Current().Events().RunQueuedApcs();

		// Fire any async semaphore signals
		{
			SemaphoreOte* sem;
			while( !( ( sem = VirtualMachine::Current().Events().NextSignal() )->IsNil() ) ) {
				ProcessScheduler::SignalSemaphore( sem );
				// Queue leaves ref. count raised so object does not go away
				sem->CountDown();
			}
		}

		// Send the first interrupt (if any) to the destination process, which may not be the
		// process that would otherwise run, and indeed that process may not be ready to run. Thus
		// we may need to interrupt a process waiting on a Semaphore, and/or reschedule.
		Oop oopInterrupt;
		ProcessOte* oteProcess;
		Oop oopArg;
		if( VirtualMachine::Current().Events().NextInterrupt( oopInterrupt, oteProcess, oopArg ) ) {
			assert( !oteProcess->IsNil() );
			// Note that the arg has a ref. count from the queue after popped, removed by SendVmInterrupt
#ifdef _DEBUG
			Trace()
				<< L"Interrupting " << oteProcess << std::endl
				<< L"	with "
				<< VmInterrupts::Name( static_cast<VmInterrupt>( oopInterrupt ) ) << L"(" << FromOop<Ote*>( oopArg ) << L")"
				<< std::endl;
#endif
			// We know the process won't actually get deleted because of the ZCT
			// In any case it is very unlikely its count will actually drop to zero, because
			// that would only happen for a suspended process that is only referenced from
			// the interrupt queue.
			oteProcess->CountDown();
			assert( !oteProcess->IsFree() );

			bool moreInterrupts = VirtualMachine::Current().Events().HasInterrupts();

			VirtualMachine::Current().Events().Unlock();

			// Handle the first interrupt only (disable interrupts)
			SendVmInterrupt( oteProcess, static_cast<VmInterrupt>( oopInterrupt ), oopArg );

			// We only process the first interrupt, so there may still be some pending
			// We leave the flag set if appropriate
			if( moreInterrupts )
				VirtualMachine::Current().Events().SetPending();

			// Interrupts take priority over synchronous and asynchronous switches
			bInterrupted = TRUE;
		} else {
			VirtualMachine::Current().Events().Unlock();
		}
	}

	return bInterrupted;
}

// Answers whether a new process became ready
// If interrupts are disabled, then no asynchronous interrupts or semaphores are processed
// BUT a process switch due to a synchronous operation can still occur. This allows suspending
// and resuming of processes with interrupts disabled. Signalling or waiting on a semaphore
// automatically re-enables interrupts.
BOOL Interpreter::CheckProcessSwitch()
{
	// Interpreter::CheckReferencesNoFix();

	ASSERT( GetCurrentThreadId() == MainThreadId() );

	if( !VirtualMachine::Current().Events().AreInterruptsDisabled() )
		if( FireAsyncEvents() )
			return TRUE;

	if( ProcessScheduler::IsNewProcessWaiting() ) {
#ifdef _DEBUG
		if( VirtualMachine::Current().Events().AreInterruptsDisabled() )
			Trace() << L"WARNING: Switching processes with interrupts disabled" << std::endl;
#endif

		// Shouldn't happen that attempt to switch to same process
		// but if we do it doesn't matter
		SwitchTo( ProcessScheduler::NewProcess() );

		// Nil out newProcess register removing extra ref.
		ProcessScheduler::ClearNewProcess();

#ifdef _DEBUG
		if( abs( ExecutionTrace::Level() ) > 0 )
			CheckReferences();
#endif

		return TRUE;
	}

	// Interpreter::CheckReferences();

	return FALSE;
}

// Resuspend the active process on the specified list and reschedule
// Called by iret primitive if interrupt took process off a suspending list
//
// One scenario to consider is where the idle process handles an interrupt. Since this is
// normally ready to run, when the interrupt returns it will get replaced on ready list.
// However if it is the only available process, then it will be immediately taken back off
// that list to continue execution.
LinkedListOte* Interpreter::ResuspendActiveOn( LinkedListOte* oteList )
{
	ProcessOte* oteActive = ActualActiveProcessPointer();
	LinkedListOte* list = ResuspendProcessOn( oteActive, oteList );
#ifdef _DEBUG
	CheckReferences();
#endif
	return list;
}

LinkedListOte* Interpreter::ResuspendProcessOn( ProcessOte* oteProcess, LinkedListOte* oteList )
{
	assert( !oteList->IsNil() );

	// This must either be a request to push the active process onto a list, or it must already be waiting on a list.
	// If not, the Reschedule call will schedule another process to run, and the active process will effectively be suspended.
	assert( oteProcess == ProcessScheduler::ActiveProcessPointer() || ProcessScheduler::ActiveProcess()->IsWaiting() );

	// Nasty, but...
	if( oteList->m_oteClass == Pointers.ClassSemaphore ) {
		// We need to see if the Semaphore now has any excess signals
		// to avoid incorrectly suspending the process
		Semaphore* sem = static_cast<Semaphore*>( oteList->m_location );
		assert( IsIntegerObject( sem->m_excessSignals ) );
		auto excessSignals = IntegerValueOf( sem->m_excessSignals );

		if( excessSignals > 0 ) {
			sem->m_excessSignals -= 2;
			// Process is ready to run, queue it for scheduling
			ProcessScheduler::MakeReady( oteProcess );
		} else {
			// Add the process to the end of the Semaphore's wait queue
			ProcessScheduler::QueueProcessOn( oteProcess, oteList );
		}
	} else {
		// Put the process back on the list for scheduling
		ProcessScheduler::QueueProcessOn( oteProcess, oteList );
	}

	// schedule and perform process switch
	BOOL bSuccess = Reschedule();
	if( !bSuccess ) {
		assert( !ProcessScheduler::IsNewProcessWaiting() );
		// Remove the extra ref left by ProcessScheduler::Schedule()
		ActualActiveProcessPointer()->CountDown();
	}

#ifdef _DEBUG
	CheckReferences();
#endif

	return oteList;
}

BOOL Interpreter::Reschedule()
{
	// Normally one would call ProcessScheduler::MakeReady( active ) or ResuspendActiveOn() before calling this
	// to ensure current process remains alive. If you don't then current process
	// will drop out of the scheduler.
	assert( ProcessScheduler::ActiveProcess()->IsWaiting() );

	ProcessScheduler::Schedule();
	return CheckProcessSwitch();
}

// The sampler has already been set to count the steps
void Interpreter::StepProcess( ProcessOte* oteProcess )
{
	ProcessOte* activeProcess = ProcessScheduler::ActiveProcessPointer();
	if( activeProcess != oteProcess ) {
		ProcessScheduler::MakeReady( activeProcess );
		ProcessScheduler::ClearNewProcess();
		// Forcibly switch to the stepped process regardless of priorities
		SwitchTo( oteProcess );
	}

	// Disable process switching, enable break
	VirtualMachine::Current().Events().DisableInterrupts( true );
	VirtualMachine::Current().Events().SetPending();
	m_bStepping = true;
}

_PrimitiveFailureCode Interpreter::SuspendProcess( ProcessOte* processPointer )
{
	ProcessOte* active = ProcessScheduler::ActiveProcessPointer();
	if( processPointer == active ) {
		// If the active process suspends itself, we must re-enable interrupts as we don't
		// know who will run next, and whether interrupts will ever then get re-enabled.
		VirtualMachine::Current().Events().DisableInterrupts( false );

#ifdef _DEBUG
		{
			Process* process = processPointer->m_location;

			// It is important to remove this self reference
			// replaceStackTopObjectNoRefCnt(Oop(Pointers.Nil));
			// Mark the Process as suspended (it will not be on any lists)
			assert( !process->IsWaiting() );
		}
#endif

		// TODO: Use SuspendActive here - need to rewrite slightly
		if( ProcessScheduler::Schedule() == processPointer )
			return _PrimitiveFailureCode::Retry;

		CheckProcessSwitch();
#ifdef _DEBUG
		if( abs( ExecutionTrace::Level() ) > 0 )
			CheckReferences();
#endif
		// A process switch MUST occur
		assert( processPointer != ProcessScheduler::ActiveProcessPointer() );
	} else {
		Process* process = processPointer->m_location;
		// The receiver is not (now) the activeProcess, remove from Processor or Semaphore list
		if( process->IsWaiting() ) {
			if( process->IsWaitingOn( reinterpret_cast<LinkedListOte*>( ( ProcessScheduler::Scheduler()->m_pendingTerms ).get() ) ) )
				return _PrimitiveFailureCode::ThreadIsTerminating; // Process is pending termination

			// N.B. In a runtime system we do not check the type of process.m_myList,
			// but just assume it is a kind of LinkedList, if it isn't (which could
			// only occur if the user has fiddled with it in an inspector) then it's
			// just too bad, and a crash will almost certainly result!
			LinkedList* suspendingList = process->SuspendingList()->m_location;

			// The removed link has an artificially raised ref. count to prevent
			// it going away should it be needed
			( suspendingList->Remove( processPointer ) )->CountDown();
		} else
			return _PrimitiveFailureCode::AlreadyComplete; // Process already suspended
	}

	return _PrimitiveFailureCode::NoError;
}

bool Interpreter::TerminateOverlapped( ProcessOte* oteProc )
{
	// Must be active or suspended by the time we get here
	Process* proc = oteProc->m_location;

	OverlappedCallPtr pOverlapped( proc->GetOverlappedCall() );
	if( pOverlapped ) {
		// Need to ensure process remains around at least until the thread terminates
		// Note that we don't actually 'suspend' the process, but put it on a Semaphore
		// like terminations pending list
		LinkedListOte* otePending = reinterpret_cast<LinkedListOte*>( ( ProcessScheduler::Scheduler()->m_pendingTerms ).get() );

		if( !proc->IsWaitingOn( otePending ) ) {
			ProcessScheduler::QueueProcessOn( oteProc, otePending );

#ifdef _DEBUG
			Trace() << std::hex << GetCurrentThreadId() << L": Queueing terminate to " << *pOverlapped << L" in process " << FromOop<Ote*>( proc->Name() ) << std::endl;
#endif
			// Queue an APC to raise a terminate exception in the overlapped call thread.
			// The overlapped thread will queue an APC back to this thread from its termination
			// handler to let us know when it has really terminated, at which point we can take
			// the process off the PendingTerms list, and allow the corresponding Smalltalk
			// process to die.
			pOverlapped->QueueTerminate();

			if( ProcessScheduler::ActiveProcessPointer() == oteProc )
				Reschedule();

			// The process must wait for the associated overlapped call thread to terminate
			return true;
		} else {
			// We don't need to do anything as a previous attempt has been made to
			// terminate this process and we are still waiting for the overlapped
			// call thread to respond
			assert( FALSE ); // Actually I don't think we can get here
		}
	}

	// The process can be terminated immediately
	return false;
}

SmallUinteger Interpreter::IndexOfSp( Oop* sp )
{
	return ActualActiveProcess()->IndexOfSp( sp );
}
