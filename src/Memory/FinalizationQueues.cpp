/******************************************************************************

	File: FinalizationQueues.cpp

	Description:

	The finalization and bereavement queues (FinalizationQueues.h)

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "Interpreter.h"
#include "AsyncEvents.h"
#include "FinalizationQueues.h"
#include "ObjectTable.h"
#include "VirtualMachine.h"

// Smalltalk classes
#include "StMemoryManager.h"
#include "ObjectPrinter.h"

using namespace St;


///////////////////////////////////////////////////////////////////////////////

// The argument has had a temporary reprieve; we place it on the finalization queue to permit it to
// fulfill its last requests. At the moment the queue is FILO.

void FinalizationQueues::QueueForFinalization( Ote* ote )
{
	ASSERT( !IsIntegerObject( ote ) );
	ASSERT( !ObjectTable::IsPermanent( ote ) );
	m_finalizations.Push( ote );
}

void FinalizationQueues::QueueForFinalization( Ote* ote, SmallUinteger highWater )
{
	QueueForFinalization( ote );
	VirtualMachine::Current().Events().Signal( Pointers.FinalizeSemaphore );

	size_t count = m_finalizations.Count();
	// Only raise interrupt when high water mark is hit!
	if( count == highWater )
		VmInterrupts::Queue( VmInterrupt::HospiceCrisis, IntegerObjectOf( count ) );
}

void FinalizationQueues::QueueForBereavement( Ote* ote, Oop losses )
{
	ASSERT( ote->IsWeak() );
	ASSERT( IsIntegerObject( losses ) );

	// Must keep OopsPerBereavementEntry in sync. with num objects pushed here
	m_bereavements.Push( ToOop( ote ) );
	m_bereavements.Push( losses );
}

void FinalizationQueues::ScheduleFinalization()
{
	// Signal the bereavement semaphore first, since it belongs to a very high priority
	// process, and we'll only need to do more work switching to it if we signal it
	// after the finalize semaphore
	// MemoryManager& memMan = GetMemoryManager();
	if( !m_bereavements.IsEmpty() ) {
		SemaphoreOte* bereavementsSemaphore = Pointers.BereavementSemaphore; // memMan.m_bereavements;
		if( !bereavementsSemaphore->IsNil() ) {
#ifdef _DEBUG
			{
				tracelock lock( Trace() );
				Trace() << L"Signalling undertaker process" << std::endl;
			}
#endif
			VirtualMachine::Current().Events().Signal( bereavementsSemaphore );
		}
	}
	if( !m_finalizations.IsEmpty() ) {
		SemaphoreOte* finalizationSemaphore = Pointers.FinalizeSemaphore; // memMan.m_lastRequests;
		if( !finalizationSemaphore->IsNil() ) {
#ifdef _DEBUG
			{
				tracelock lock( Trace() );
				Trace() << L"Signalling finalizer process" << std::endl;
			}
#endif
			VirtualMachine::Current().Events().Signal( finalizationSemaphore );
		}
	}

	MemoryManager* memMan = ObjectMemory::GetMemoryManager();
	size_t count = m_finalizations.Count();
	// Raise interrupt when at or above high water mark
	if( count >= (SmallUinteger) IntegerValueOf( memMan->m_hospiceHighWater ) )
		VmInterrupts::Queue( VmInterrupt::HospiceCrisis, IntegerObjectOf( count ) );
}

///////////////////////////////////////////////////////////////////////////////

// Remove a request from the finalize queue and answer it (answer nil if none pending).
Ote* FinalizationQueues::DequeueForFinalization()
{
	return m_finalizations.Pop();
}

Ote* FinalizationQueues::DequeueBereaved( VariantObject* out )
{
	Ote* answer;
	if( m_bereavements.IsEmpty() )
		answer = Pointers.False;
	else {
		for( auto i = 0u; i < OopsPerBereavementEntry; i++ ) {
			ObjectMemory::CountDown( out->m_fields[ i ] );
			out->m_fields[ i ] = m_bereavements.Pop();
		}
		answer = Pointers.True;

		ASSERT( !IsIntegerObject( out->m_fields[ 0 ] ) );
		ASSERT( FromOop<Ote*>( out->m_fields[ 0 ] )->IsWeak() );
		ASSERT( IsIntegerObject( out->m_fields[ 1 ] ) );
	}

	return answer;
}

///////////////////////////////////////////////////////////////////////////////

void FinalizationQueues::Initialize()
{
	ArrayOte* finalizeQueue = _Pointers.FinalizeQueue;
	ASSERT( finalizeQueue->m_oteClass == Pointers.ClassArray );
	m_finalizations.UseBuffer( finalizeQueue, FinalizeQueueGrowth, true );

	ArrayOte* bereavementQueue = _Pointers.BereavementQueue;
	ASSERT( bereavementQueue->m_oteClass == Pointers.ClassArray );
	m_bereavements.UseBuffer( bereavementQueue, BereavementQueueGrowth, true );
}

void FinalizationQueues::OnCompact()
{
	m_finalizations.OnCompact();
	m_bereavements.OnCompact();
}
