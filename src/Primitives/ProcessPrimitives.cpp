/******************************************************************************

	File: ProcessPrimitives.cpp

	Description:

	The primitives of processes, semaphores and the scheduler (class
	ProcessPrimitives).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "Interpreter.h"
#include "ProcessPrimitives.h"
#include "AsyncEvents.h"
#include "VirtualMachine.h"
#include "ProcessScheduler.h"
#include "OverlappedCall.h"

// Smalltalk classes
#include "StProcess.h"

using namespace St;

Oop* ProcessPrimitives::YieldActive( Oop* const, primargcount_t )
{
	Interpreter::YieldActiveProcess();
	return Interpreter::m_registers.m_stackPointer;
}

// Fails if the process is already suspended or terminating, or if it is the
// active process and no other process is ready to run
Oop* ProcessPrimitives::Suspend( Oop* const sp, primargcount_t )
{
	ProcessOte* processPointer = FromOop<ProcessOte*>( *sp );

	_PrimitiveFailureCode nRet = Interpreter::SuspendProcess( processPointer );
	if( nRet != _PrimitiveFailureCode::NoError )
		return Primitive::Failure( nRet );

	return Interpreter::PrimitiveSuccess( 0 ); // OK, suspended
}

Oop* ProcessPrimitives::EnableInterrupts( Oop* const sp, primargcount_t argCount )
{
	Oop arg = *sp;
	if( arg == (Oop) Pointers.True ) {
		bool wasDisabled = VirtualMachine::Current().Events().DisableInterrupts( false );
		*( sp - 1 ) = ToOop( wasDisabled ? Pointers.False : Pointers.True );
		return sp - 1;
	} else if( arg == (Oop) Pointers.False ) {
		bool wasDisabled = VirtualMachine::Current().Events().DisableInterrupts( true );
		*( sp - 1 ) = ToOop( wasDisabled ? Pointers.False : Pointers.True );
		return sp - 1;
	} else
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
}

Oop* ProcessPrimitives::QueueInterrupt( Oop* const sp, primargcount_t )
{
	// Queue an aysnchronous interrupt to the receiving process
	ProcessOte* oteReceiver = FromOop<ProcessOte*>( *( sp - 2 ) );
	Oop arg = *( sp - 1 );

	if( IsIntegerObject( arg ) ) {
		VmInterrupt interrupt = static_cast<VmInterrupt>( arg );

		Process* targetProcess = oteReceiver->m_location;
		if( targetProcess->m_suspendedFrame != ToOop( Pointers.Nil ) ) {
			VirtualMachine::Current().Events().QueueInterrupt( oteReceiver, interrupt, *sp );
			return sp - 2;
		} else
			return Primitive::Failure( _PrimitiveFailureCode::IllegalStateChange );
	} else
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
}

// Separate atPut primitive is needed to write to the stack because the active process
// stack is not reference counted.
Oop* ProcessPrimitives::StackAtPut( Oop* const sp, primargcount_t )
{
	Oop indexPointer = *( sp - 1 );
	if( !IsIntegerObject( indexPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );

	SmallInteger index = IntegerValueOf( indexPointer );
	if( index < 1 )
		return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

	Interpreter::ResizeActiveProcess();

	ProcessOte* oteReceiver = FromOop<ProcessOte*>( *( sp - 2 ) );
	Process* receiverProcess = static_cast<Process*>( oteReceiver->m_location );
	if( static_cast<size_t>( index ) > receiverProcess->StackSize( oteReceiver ) )
		return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

	Oop argPointer = *sp;
	Oop oopExisting = receiverProcess->m_stack[ index - 1 ];

	// No ref. counting required writing to active process stack
	if( oteReceiver != Interpreter::m_registers.m_oteActiveProcess ) {
		ObjectMemory::CountUp( argPointer );
		ObjectMemory::CountDown( oopExisting );
	}

	receiverProcess->m_stack[ index - 1 ] = argPointer;
	*( sp - 2 ) = argPointer;
	return sp - 2;
}

Oop* ProcessPrimitives::Signal( Oop* const sp, primargcount_t )
{
	SemaphoreOte* receiver = FromOop<SemaphoreOte*>( *sp );
	assert( ObjectMemory::FetchClassOf( ToOop( receiver ) ) == Pointers.ClassSemaphore );

	// Sending #signal always re-enables interrupts (inside signalSemaphore)
	ProcessScheduler::SignalSemaphore( receiver );
	Interpreter::CheckProcessSwitch();
	return Interpreter::PrimitiveSuccess( 0 );
}

Oop* ProcessPrimitives::SetSignals( Oop* const sp, primargcount_t )
{
	Oop integerPointer = *sp;
	if( !IsIntegerObject( integerPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Must be a SmallInteger

	// Causes interrupts to be re-enabled to prevent carry over
	// of disabled state to another process
	VirtualMachine::Current().Events().DisableInterrupts( false );

	Oop semaphorePointer = *( sp - 1 );
	Interpreter::m_registers.m_stackPointer = sp - 1;

	assert( ObjectMemory::FetchClassOf( semaphorePointer ) == Pointers.ClassSemaphore );
	SemaphoreOte* oteSem = FromOop<SemaphoreOte*>( semaphorePointer );
	Semaphore* sem = oteSem->m_location;

	SmallInteger signals = IntegerValueOf( integerPointer );
	assert( IsIntegerObject( sem->m_excessSignals ) );

	if( !sem->IsEmpty() ) {
		assert( sem->m_excessSignals == ZeroPointer );
		do {
			ProcessScheduler::ResumeFirst( sem );
			if( signals == 0 )
				break;
			signals--;
		} while( !sem->IsEmpty() );
		Interpreter::CheckProcessSwitch();
	}

	sem->m_excessSignals = IntegerObjectOf( signals );

	return Interpreter::PrimitiveSuccess( 0 );
}

Oop* ProcessPrimitives::Wait( Oop* const sp, primargcount_t )
{
	// Interpreter::CheckReferences();

	Oop oopTimeout = *( sp - 1 );
	if( !IsIntegerObject( oopTimeout ) ) {
		Ote* oteArg = FromOop<Ote*>( oopTimeout );
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Must be a SmallInteger
	}

	// -1 (INFINITE as a signed number) or 0
	const SmallInteger timeout = IntegerValueOf( oopTimeout );
	if( timeout != static_cast<int32_t>( INFINITE ) && timeout != 0 )
		return Primitive::Failure( _PrimitiveFailureCode::NotSupported );

	Ote* oteRetValHolder = FromOop<Ote*>( *sp );
	if( IsIntegerObject( oteRetValHolder ) || oteRetValHolder->IsBytes() ||
		oteRetValHolder->WordSize() == ObjectHeaderSize )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 ); // Must be a suitable value holder

	SemaphoreOte* thisReceiver = FromOop<SemaphoreOte*>( *( sp - 2 ) );
	Semaphore* sem = thisReceiver->m_location;

	// Any arguments are integers or no change to ref. count
	Interpreter::m_registers.Pop( 2 );

	// Sending #wait implicity re-enables interrupts
	// This is to prevent interrupts remaining disabled forever, which might happen
	// if the active process remains waiting forever.
	VirtualMachine::Current().Events().DisableInterrupts( false );

	assert( !Interpreter::ActualActiveProcess()->IsWaiting() );
	assert( Interpreter::ActualActiveProcess()->Next()->IsNil() );
	assert( !ProcessScheduler::IsNewProcessWaiting() );

	// BUG FIX: We must suspend frame properly in case semaphore signalled asynchronously
	// and handled at start of CheckProcessSwitch() because the semaphore signalling code
	// needs to access the suspended stack pointer in order to update value holder in v3.
	Interpreter::m_registers.PrepareToSuspendProcess();

	int nAnswer = sem->Wait( thisReceiver, Interpreter::ActualActiveProcessPointer(), static_cast<int>( timeout ) );

	Oop oopAnswer = IntegerObjectOf( nAnswer );

	// Assign result into temporary in the active context
	VariantObject* retValHolder = static_cast<VariantObject*>( oteRetValHolder->m_location );
	ObjectMemory::CountDown( retValHolder->m_fields[ 0 ] );
	retValHolder->m_fields[ 0 ] = oopAnswer;

	oopAnswer = ToOop( oteRetValHolder );

	*Interpreter::m_registers.m_stackPointer = oopAnswer;

	Interpreter::CheckProcessSwitch();
#ifdef _DEBUG
	if( abs( ExecutionTrace::Level() ) > 0 )
		Interpreter::CheckReferences();
#endif
	return Interpreter::PrimitiveSuccess( 0 );
}

// Uses, but does not modify, instructionPointer and stackPointer
// Does not modify pHome or pMethod
Oop* ProcessPrimitives::Resume( Oop* const sp, primargcount_t argumentCount )
{
#ifdef _DEBUG
	//	if (abs(ExecutionTrace::Level()) > 0)
	Interpreter::CheckReferences();
#endif
	if( argumentCount > 1 )
		return Primitive::Failure( _PrimitiveFailureCode::WrongNumberOfArgs ); // Too many arguments

	ProcessOte* receiverProcess = FromOop<ProcessOte*>( *( sp - argumentCount ) );
	Process* proc = receiverProcess->m_location;
	// We can only resume processes which are not waiting on a queue
	// already (i.e. Schedulable processes in a Ready state, and Processes
	// waiting on a Semaphore, should not be resumed, only suspended
	// processes.
	if( proc->IsWaiting() )
		return Primitive::Failure( _PrimitiveFailureCode::IllegalStateChange );

	LinkedListOte* oteList;
	if( argumentCount == 0 || ( oteList = FromOop<LinkedListOte*>( *sp ) )->IsNil() ) {
		if( !ProcessScheduler::Resume( receiverProcess ) )
			return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
	} else {
		assert( ObjectMemory::IsKindOf( (Ote*) oteList, Pointers.ClassSemaphore->m_location->m_superclass ) );
		ProcessScheduler::MakeReady( ProcessScheduler::ActiveProcessPointer() );
		Interpreter::ResuspendProcessOn( receiverProcess, oteList );
	}

	Interpreter::CheckProcessSwitch();
#ifdef _DEBUG
	//	if (abs(ExecutionTrace::Level()) > 0)
	Interpreter::CheckReferences();
#endif

	return Interpreter::PrimitiveSuccess( 0 );
}

// Change the priority of the receiver to the argument.
// Fail if the argument is not a SmallInteger in the range 1..max priority
// Answers the processes old priority
Oop* ProcessPrimitives::SetPriority( Oop* const sp, primargcount_t )
{
	//	Interpreter::CheckReferences();
	Oop argPointer = *sp;
	if( !IsIntegerObject( argPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Must be a SmallInteger

	SmallUinteger newPriority = IntegerValueOf( argPointer );
	ProcessorScheduler* sched = ProcessScheduler::Scheduler();
	ArrayOte* listsArrayPointer = sched->m_processLists;
	if( newPriority > listsArrayPointer->PointersSize() )
		return Primitive::Failure( _PrimitiveFailureCode::IntegerOutOfRange ); // Priority out of range

	// Changing a processes priority implicitly enables interrupts
	// This is because the interrupt disabled state should not be
	// carried over to other processes, as they may not be expecting
	// to be run with interrupts disabled, and may never re-enable them.
	VirtualMachine::Current().Events().DisableInterrupts( false );

	ProcessOte* receiverPointer = FromOop<ProcessOte*>( *( sp - 1 ) );

	Process* process = receiverPointer->m_location;
	SmallUinteger oldPriority = process->Priority();
	process->SetPriority( newPriority );

	// Answer the previous priority (we do this now in case a Process switch occurs
	// as then we'd end up putting the result on the wrong stack!)
	*( sp - 1 ) = IntegerObjectOf( oldPriority );

	// Pop SmallInteger argument before context switch
	Interpreter::m_registers.m_stackPointer = sp - 1;

	if( receiverPointer == ProcessScheduler::ActiveProcessPointer() ) {
		// Active process is changing its priority

		if( newPriority < oldPriority ) {
			// Priority reduced, may need to run another process
			Interpreter::YieldActiveProcess();
		}
		// else priority same or increased, leave it running
	} else {
		// Changing priority of a process which is currently inactive depends
		// on its state. If its Suspended, Terminated, or Waiting, then we've
		// nothing further to do. If, however, its Ready then we need to place
		// it in the correct list, and reschedule
		if( process->IsReady() ) {
			LinkedList* suspendingList = process->SuspendingList()->m_location;
			// The removed link has an artificially raised ref. count to prevent
			// it going away should it be needed (removeLinkFromList can return nil)
			( suspendingList->Remove( receiverPointer ) )->CountDown();
			assert( !receiverPointer->IsFree() );
			// Reschedule by attempting to resume the process whose priority has changed
			ProcessScheduler::Resume( receiverPointer );
			Interpreter::CheckProcessSwitch();
		}
	}

	return Interpreter::PrimitiveSuccess( 0 );
}

// Uses, but does not modify, instructionPointer and stackPointer
// Does not modify pHome or pMethod
Oop* ProcessPrimitives::SingleStep( Oop* const sp, primargcount_t argumentCount )
{
	SmallInteger steps;
	switch( argumentCount ) {
	case 0:
		steps = 1; // Default is 2 because of the interrupt return method?
		break;

	case 1: {
		Oop oopSteps = *sp;
		if( !IsIntegerObject( oopSteps ) )
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Must be a SmallInteger
		steps = IntegerValueOf( oopSteps );
	} break;
	default:
		return Primitive::Failure( _PrimitiveFailureCode::WrongNumberOfArgs ); // Too many arguments
	}

	ProcessOte* receiverProcess = FromOop<ProcessOte*>( *( sp - argumentCount ) );
	Process* proc = receiverProcess->m_location;

	// Detect terminated, or pending termination, processes
	if( proc->SuspendedFrame() == Oop( Pointers.Nil ) )
		return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );

	// We must kill the sampling timer to prevent it upsetting results
	VirtualMachine::Current().Sampler().CountSteps( steps );

	LinkedListOte* oteList = proc->SuspendingList();

	// We have to be able to single step processes which are either suspended
	// or waiting on on a queue (i.e. Schedulable processes in a Ready state)
	// Processes waiting on a Semaphore, cannot be single stepped.
	if( !oteList->IsNil() ) {
		if( oteList->m_oteClass == Pointers.ClassSemaphore )
			return Primitive::Failure( _PrimitiveFailureCode::IllegalStateChange );

		// The process is waiting on a list (i.e. its not just suspended)
		// so we'll remove it from that list, and
		LinkedList* suspendingList = oteList->m_location;
		// The removed link has an artificially raised ref. count to prevent
		// it going away should it be needed (removeLinkFromList can return nil)
		( suspendingList->Remove( receiverProcess ) )->CountDown();
	}

	Interpreter::m_registers.Pop( argumentCount + 1 );

	Interpreter::StepProcess( receiverProcess );

	return Interpreter::PrimitiveSuccess( 0 );
}

// Terminate the caller - really just a suspend which also nils the suspended context
// This is necessary because otherwise if the active process attempts to terminate itself,
// then it won't get as far as nilling out the suspended context. The alternative is to
// use another process to do the nilling, but that seems more error prone and consumes
// more resources than this very simple primitive.
Oop* ProcessPrimitives::Terminate( Oop* const sp, primargcount_t )
{
	ProcessOte* processPointer = FromOop<ProcessOte*>( *sp );

	_PrimitiveFailureCode nRet = Interpreter::SuspendProcess( processPointer );
	if( nRet != _PrimitiveFailureCode::NoError )
		return Primitive::Failure( nRet );

	assert( !processPointer->IsFree() );

	if( !Interpreter::TerminateOverlapped( processPointer ) ) {
		if( !processPointer->IsFree() ) {
			// Terminated processes are recognisable because they have no suspended context,
			// and no suspending list
			Process* process = processPointer->m_location;
			// Terminated processes can be spotted by their nilled out context. They cannot be restarted (easily)
			process->ClearSuspendedFrame();
		}
	}

#ifdef _DEBUG
	//	if (abs(ExecutionTrace::Level()) > 0)
	//		Interpreter::CheckReferences();
#endif
	return Interpreter::PrimitiveSuccess( 0 );
}

Oop* ProcessPrimitives::UnwindInterrupt( Oop* const, primargcount_t )
{
	// Terminate any overlapped call outstanding for the process, this may need to suspend the process
	// and so this may cause a context switch
	ProcessOte* oteActive = Interpreter::ActualActiveProcessPointer();
	OverlappedCallPtr pOverlapped( oteActive->m_location->GetOverlappedCall() );
	if( pOverlapped ) {
		OverlappedCall::States state = pOverlapped->BeUnwinding();
		if( state == OverlappedCall::States::Ready ) {
			// Thread was just waiting calls - return it to idle
			pOverlapped->BeUnwound();
		} else {
			Interpreter::TerminateOverlapped( oteActive );
		}
	}
	return Interpreter::PrimitiveSuccess( 0 );
}
