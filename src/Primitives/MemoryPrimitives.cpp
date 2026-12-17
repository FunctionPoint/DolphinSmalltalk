/******************************************************************************

	File: MemoryPrimitives.cpp

	Description:

	The primitives that query the object memory, collect garbage or change
	references throughout it (class MemoryPrimitives).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "GarbageCollector.h"
#include "ObjectQueries.h"
#include "ObjectTable.h"
#include "Interpreter.h"
#include "MemoryPrimitives.h"
#include "AsyncEvents.h"
#include "FinalizationQueues.h"
#include "VirtualMachine.h"

// Smalltalk classes
#include "StBehavior.h"
#include "StArray.h"
#include "StProcess.h"

using namespace St;

Oop* MemoryPrimitives::AllInstances( Oop* const sp, primargcount_t )
{
	BehaviorOte* receiver = FromOop<BehaviorOte*>( *sp );

	ArrayOte* instances = ObjectQueries::InstancesOf( receiver );
	*sp = ToOop( instances );
	ZeroCountTable::Add( reinterpret_cast<Ote*>( instances ) );
	return sp;
}

Oop* MemoryPrimitives::AllSubinstances( Oop* const sp, primargcount_t )
{
	BehaviorOte* receiver = FromOop<BehaviorOte*>( *sp );
	ArrayOte* instances = ObjectQueries::SubinstancesOf( receiver );
	*sp = ToOop( instances );
	ZeroCountTable::Add( reinterpret_cast<Ote*>( instances ) );
	return sp;
}

Oop* MemoryPrimitives::InstanceCounts( Oop* const sp, primargcount_t )
{
	Oop arg = *sp;
	if( !IsIntegerObject( arg ) ) {
		Ote* oteArg = FromOop<Ote*>( arg );
		if( oteArg == Pointers.Nil || oteArg->m_oteClass == Pointers.ClassArray ) {
			ArrayOte* counts = ObjectQueries::InstanceCounts( reinterpret_cast<ArrayOte*>( oteArg ) );
			*( sp - 1 ) = ToOop( counts );
			ZeroCountTable::Add( reinterpret_cast<Ote*>( counts ) );
			return sp - 1;
		}
	}

	return Primitive::Failure( _PrimitiveFailureCode::ObjectTypeMismatch );
}

Oop* MemoryPrimitives::ObjectCount( Oop* const sp, primargcount_t )
{
	*sp = IntegerObjectOf( ObjectMemory::OopsUsed() );
	return sp;
}

Oop* MemoryPrimitives::OneWayBecome( Oop* const sp, primargcount_t )
{
	Oop receiver = *( sp - 1 );
	Oop arg = *sp;

	if( !IsIntegerObject( receiver ) && !IsIntegerObject( arg ) ) {
		if( receiver != arg ) {
			Ote* oteReceiver = FromOop<Ote*>( receiver );
			if( !ObjectTable::IsPermanent( oteReceiver ) ) {
				Ote* oteArg = FromOop<Ote*>( arg );
				ObjectMemory::OneWayBecome( oteReceiver, oteArg );
				return sp - 1;
			} else
				return Primitive::Failure( _PrimitiveFailureCode::ObjectTypeMismatch );
		} else
			return sp - 1;
	}
	return Primitive::Failure( _PrimitiveFailureCode::ObjectTypeMismatch );
}

Oop* MemoryPrimitives::DequeueForFinalization( Oop* const sp, primargcount_t )
{
	// Dequeue an entry from the finalization queue, and answer it. Answers nil if the queue is empty
	Ote* ote = VirtualMachine::Current().Finalization().DequeueForFinalization();
	*sp = ToOop( ote );
	ote->CountDown();
	return sp;
}

// Remove a request from the last request queue, nil if none pending. Fails if argument is not an
// array of the correct length to receiver the popped Queue entry (currently 2 objects)
// Answers nil if the queue is empty, or the argument if an entry was successfully popped into it
Oop* MemoryPrimitives::DequeueBereaved( Oop* const sp, primargcount_t )
{
	Oop argPointer = *sp;
	if( IsIntegerObject( argPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );

	PointersOte* oteArray = FromOop<PointersOte*>( argPointer );
	VariantObject* array = oteArray->m_location;
	if( oteArray->m_oteClass != Pointers.ClassArray ||
		oteArray->PointersSize() != FinalizationQueues::OopsPerBereavementEntry )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );

	// DequeueBereaved returns Pointers.True or Pointers.False
	Ote* answer = VirtualMachine::Current().Finalization().DequeueBereaved( array );
	*( sp - 1 ) = ToOop( answer );
	return sp - 1;
}

Oop* MemoryPrimitives::AllReferences( Oop* const sp, primargcount_t )
{
	// Make sure we don't include refs above TOS as these are invalid - also don't include the ref to the receiver on the stack
	bool includeWeakRefs = *sp == ToOop( Pointers.True );

	// Resize the active process to exclude the receiver and arg (if any) to the primitive
	Process* pActiveProcess = Interpreter::m_registers.m_pActiveProcess;
	size_t words = sp - 1 - reinterpret_cast<const Oop*>( pActiveProcess );
	Interpreter::m_registers.m_oteActiveProcess->SetSize( words * sizeof( Oop ) );

	Oop receiver = *( sp - 1 );
	ArrayOte* refs = ObjectQueries::ReferencesTo( receiver, includeWeakRefs );

	*( sp - 1 ) = ToOop( refs );
	ZeroCountTable::Add( (Ote*) refs );
	return sp - 1;
}

Oop* MemoryPrimitives::CollectGarbage( Oop* const sp, primargcount_t argCount )
{
#ifdef _DEBUG
	Interpreter::m_registers.m_stackPointer = sp;
	Interpreter::CheckReferences();
#endif

	uintptr_t gcFlags = 0;
	if( argCount ) {
		ASSERT( argCount == 1 );
		Oop intPointer = *sp;
		ASSERT( IsIntegerObject( intPointer ) );
		gcFlags = IntegerValueOf( intPointer );
		Interpreter::m_registers.m_stackPointer -= argCount;
	}

	Interpreter::SyncGc( gcFlags );
	return Interpreter::m_registers.m_stackPointer;
}

Oop* MemoryPrimitives::Compact( Oop* const sp, primargcount_t )
{
	// Ensure active process has the correct size and that the Zct is empty
	// and all ref counts are correct
	Interpreter::ResizeActiveProcess();

	// Compact will perform a GC, and will also change the Oops of objects
	// so any that are saved down in Smalltalk will be invalidated.
	VirtualMachine::Current().Events().Lock();
	// It is OK for compact to perform additional GrabAsyncProtects()
	SmallInteger oopsLeft = static_cast<SmallInteger>( GarbageCollector::Compact( sp ) );
	VirtualMachine::Current().Events().Unlock();

	// compact() returns -1 if unable to reserve space for a new OT. This can happen
	// if a very large maximum object setting is used on a machine with relatively little
	// virtual memory
	if( oopsLeft < 0 )
		return Primitive::Failure( _PrimitiveFailureCode::NoMemory );

	// Adjust stack before any process switch!
	*sp = IntegerObjectOf( oopsLeft );

	// N.B. May cause a process switch
	Interpreter::CheckProcessSwitch();

	return Interpreter::m_registers.m_stackPointer;
}
