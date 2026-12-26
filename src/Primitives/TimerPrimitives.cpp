// TimerPrimitives.cpp: the clock and Delay timer primitives (class
// TimerPrimitives), which use VmTimer.

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "Interpreter.h"
#include "TimerPrimitives.h"
#include "ProcessScheduler.h"
#include "VirtualMachine.h"

// Smalltalk classes
#include "StInteger.h"
#include "StProcess.h"

#ifdef _DEBUG
#include "AsyncEvents.h"
#include "ObjectPrinter.h"
#endif

using namespace St;

Oop* TimerPrimitives::MillisecondClock( Oop* const sp, primargcount_t )
{
	Oop result = Integer::NewUnsigned64( VirtualMachine::Current().Timer().MicrosecondClock() / 1000 );
	*sp = result;
	ZeroCountTable::AddOop( result );
	return sp;
}

Oop* TimerPrimitives::MicrosecondClock( Oop* const sp, primargcount_t )
{
	Oop result = Integer::NewUnsigned64( VirtualMachine::Current().Timer().MicrosecondClock() );
	*sp = result;
	ZeroCountTable::AddOop( result );
	return sp;
}

// Signal the TimingSemaphore after the specified milliseconds duration (the argument). NOTE: NOT ABSOLUTE VALUE! If the
// delay is 0, the TimingSemaphore is signalled immediately; if it is negative, the pending timer is just cancelled.
Oop* TimerPrimitives::SignalAtTick( Oop* const sp, primargcount_t )
{
	Oop tickPointer = *sp;
	SmallInteger nDelay;

	if( IsIntegerObject( tickPointer ) )
		nDelay = IntegerValueOf( tickPointer );
	else
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // ticks must be SmallInteger

	VirtualMachine::Current().Timer().Cancel();

	if( nDelay > 0 ) {
		DWORD dwErr = VirtualMachine::Current().Timer().Start( nDelay );
		if( dwErr != 0 )
			return Primitive::Failure( static_cast<_PrimitiveFailureCode>( PFC_FROM_WIN32( dwErr ) ) );
		Interpreter::m_registers.Pop( 1 ); // No ref. counting required
	} else if( nDelay == 0 ) {
#ifdef _DEBUG
		Trace() << L"Requested delay " << std::dec << nDelay << L" passed, signalling immediately" << std::endl;
#endif
		// The request time has already passed, or does not fall within the available timer resolution (i.e. it will
		// happen too soon), so signal it immediately. We must adjust stack before signalling, as may change Process
		// (and therefore stack!)
		Interpreter::m_registers.Pop( 1 );

		// N.B. Signalling may detect a process switch, but does not actually perform it
		ProcessScheduler::SignalSemaphore( Pointers.TimingSemaphore );
	}
	// else requested delay was negative - we allow this to clear down the existing timer

#ifdef _DEBUG
	if( ProcessScheduler::IsNewProcessWaiting() ) {
		ASSERT( ProcessScheduler::NewProcess()->m_oteClass == Pointers.ClassProcess );
		ProcessOte* activeProcess = ProcessScheduler::Scheduler()->m_activeProcess;

		Trace()
			<< L"signalAtTick: Caused process switch to " << ProcessScheduler::NewProcess()
			<< std::endl
			<< L"\t\tfrom " << activeProcess << std::endl
			<< L"\tasync signals " << !VirtualMachine::Current().Events().HasSignals() << L')' << std::endl;
	}
#endif

	// Delay could already have fired
	Interpreter::CheckProcessSwitch();

	return Interpreter::PrimitiveSuccess( 0 );
}
