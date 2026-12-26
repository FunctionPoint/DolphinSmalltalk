/******************************************************************************

	File: MemoryChecker.cpp

	Description:

	Consistency checks of the object memory (class MemoryChecker,
	MemoryChecker.h), in Debug builds only

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#ifdef _DEBUG

#include "MemoryChecker.h"
#include "AsyncEvents.h"
#include "Interpreter.h"
#include "ObjectHeap.h"
#include "ObjectPrinter.h"
#include "ObjectQueries.h"
#include "ObjectTable.h"
#include "VirtualMachine.h"

// Smalltalk classes
#include "StArray.h"
#include "StProcess.h"

using namespace St;

// Don't assert if a count was larger than the number of references
bool MemoryChecker::m_ignoreCountsTooLarge = true;

void MemoryChecker::CheckReferences()
{
	// If this assertion fires, then something has written off the end
	// of an object, and corrupted the heap. Possibilities to consider are:
	//	1)	Modification of a class (e.g. addition/removal of instance
	//		variables). The Behavior code in Snailtalk is still
	//		not very safe, and frequently fails to modify information
	//		about the 'shape' of classes in a running system. The solution
	//		is probably to reboot.
	//	2)	An object passed to some external API as an 'lpvoid' has the
	//		wrong size, or some error caused writing off either of its ends
	//	3)	Stack overflow (probably due to a recursive loop going too deep),
	//		though it this occurs it will likely cause a failure somewhat
	//		earlier (mostly, it seems, in either activating new methods
	//		or returnValueTo) in InterpreterBytecodeLoop.cpp).
	//
	if( ExecutionTrace::Level() > 3 )
		assert( ObjectHeap::AreLargeBlocksValid() );

	assert( ObjectHeap::AreSmallBlocksValid() );

	assert( ObjectTable::IsFreeListValid() );

	VirtualMachine::Current().Events().Lock();

	Oop* const sp = Interpreter::m_registers.m_stackPointer;

	// Now adjust for the current active process, depending on whether the ZCT has been reconciled or not
	if( !ZeroCountTable::IsReconciling() ) {
		CheckStackReferences( sp );
		Interpreter::IncStackRefs( sp );
	}

	auto errors = 0;
	uint8_t* currentRefs = new uint8_t[ ObjectTable::Size() ];
	{
		const size_t loopEnd = ObjectTable::Size();
		for( size_t i = ObjectTable::NumPermanent; i < loopEnd; i++ ) {
			Ote* ote = ObjectTable::At( i );
			if( !ote->IsFree() && ote->HeapSpace() == Spaces::Pools )
				assert( ote->SizeWithTerminator() <= ObjectHeap::MaxSmallSize );
			currentRefs[ i ] = ote->m_count;
			ote->m_count = 0;
		}
	}

	// Recalc the references
	const Ote* pEnd = ObjectTable::End();
	for( Ote* ote = ObjectTable::Begin(); ote < pEnd; ote++ )
		if( !ote->IsFree() )
			AddReferencesFrom( ote );

	Interpreter::ReincrementVmReferences();

	auto refCountTooSmall = 0;
	const size_t loopEnd = ObjectTable::Size();
	for( size_t i = ObjectTable::NumPermanent; i < loopEnd; i++ ) {
		Ote* ote = ObjectTable::At( i );
		if( currentRefs[ i ] < Ote::maxCount ) {
			if( currentRefs[ i ] != ote->m_count ) {
				bool tooSmall = currentRefs[ i ] < ote->m_count;

				tracelock lock( Trace() );

				if( tooSmall ) {
					refCountTooSmall++;
					Trace() << L"ERROR: ";
				} else
					Trace() << L"WARNING: ";

				Trace()
					<< ote << L" (Oop " << LPVOID( ote ) << L"/" << i << L") had refs " << std::dec << (int) currentRefs[ i ]
					<< L" should be " << int( ote->m_count ) << std::endl;
				errors++;

				if( tooSmall ) {
					if( !Interpreter::IsAsyncGcDisabled() ) {
						Trace() << L" Referenced From:" << std::endl;
						ArrayOte* oteRefs = ObjectQueries::ReferencesTo( ToOop( ote ), true );
						Array* refs = oteRefs->m_location;
						for( auto i = 0u; i < oteRefs->PointersSize(); i++ )
							Trace() << L"  " << FromOop<Ote*>( refs->m_elements[ i ] ) << std::endl;
						ObjectMemory::Deallocate( reinterpret_cast<Ote*>( oteRefs ) );
					}
				}

				if( Interpreter::IsAsyncGcDisabled() ) {
					// If compiler is running then async GCs are disabled, and we should leave the ref. counts
					// that are too high unaffected
					ote->m_count = currentRefs[ i ];
				}
			} else if( currentRefs[ i ] == 0 && !ote->IsFree() && !ZeroCountTable::Includes( ote ) ) {
				// Shouldn't be zero count objects around that are not in the Zct
				Trace() << ote << L" (Oop " << LPVOID( ote ) << L"/" << i << L") had zero refs" << std::endl;
				errors++;
			}
		} else {
			// Never modify the ref. count of a sticky object - let the GC collect these
			ote->BeSticky();
		}

		if( !ote->IsFree() ) {
			// Perform some basic checks that the object is valid

			// Is the class pointer valid?
			assert( ObjectMemory::IsBehavior( Oop( ote->m_oteClass ) ) );

			// Are the remaining pointers valid Oops
			if( ote->IsPointers() ) {
				VariantObject* obj = reinterpret_cast<PointersOte*>( ote )->m_location;
				size_t size = ote->PointersSize();
				for( size_t i = 0; i < size; i++ )
					assert( ObjectMemory::IsValidOop( obj->m_fields[ i ] ) );
			}
		}
	}

	// Now remove refs from the current active process that we added before checking refs
	if( !ZeroCountTable::IsReconciling() ) {
		// We have to be careful not to cause more entries to be placed in the Zct, so we need to inline this
		// operation and just count down the refs and not act when they drop to zero
		Process* pProcess = Interpreter::m_registers.m_pActiveProcess;
		for( Oop* pOop = pProcess->m_stack; pOop <= sp; pOop++ )
			if( !IsIntegerObject( *pOop ) )
				FromOop<Ote*>( *pOop )->DecRefs();

		CheckStackReferences( sp );
	}

	VirtualMachine::Current().Events().Unlock();

	assert( Interpreter::IsAsyncGcDisabled() || !refCountTooSmall );
	delete[] currentRefs;
	if( errors ) {
		assert( Interpreter::IsAsyncGcDisabled() || m_ignoreCountsTooLarge || ( ( errors - refCountTooSmall ) == 0 ) );
		// If we don't do this, the proc. may have wrong size for GC

		Interpreter::ResizeActiveProcess();
	}
}

void MemoryChecker::AddReferencesFrom( Ote* ote )
{
	assert( ote >= ObjectTable::Begin() );
	// We must also inc. ref. count on the class here
	ote->m_oteClass->CountUp();

	if( ote->IsPointers() ) {
		PointersOte* otePointers = reinterpret_cast<PointersOte*>( ote );
		VariantObject* varObj = otePointers->m_location;
		const size_t lastPointer = otePointers->PointersSize();
		for( size_t i = 0; i < lastPointer; i++ ) {
			Oop fieldPointer = varObj->m_fields[ i ];
			// The reason we don't use an ASSERT here is that, ASSERT throws
			// up a message box which causes a callback into Smalltalk to process
			// the window messages, which is not permissible during the execution
			// of a GC
			if( !IsIntegerObject( fieldPointer ) ) {
				Ote* fieldOte = FromOop<Ote*>( fieldPointer );
				if( !ObjectTable::Includes( fieldOte ) || fieldOte->IsFree() ) {
					assert( FALSE );							  // Fires if fieldPointer bad
					varObj->m_fields[ i ] = Oop( _Pointers.Nil ); // Repair the damage
				}
			}
			ObjectMemory::CountUp( fieldPointer );
		}
	}
}

void MemoryChecker::CheckStackReferences( Oop* const sp )
{
	size_t zeroCountNotInZct = 0;
	Process* pProcess = Interpreter::m_registers.m_pActiveProcess;
	// Before the first process exists there are no stack references
	if( pProcess == nullptr )
		return;
	for( Oop* pOop = pProcess->m_stack; pOop <= sp; pOop++ ) {
		Oop oop = *pOop;
		if( !IsIntegerObject( oop ) ) {
			Ote* ote = FromOop<Ote*>( oop );
			if( ote->m_count == 0 && !ZeroCountTable::Includes( ote ) ) {
				Trace() << L"WARNING: Zero count Oop not in Zct: " << ote << std::endl;
				zeroCountNotInZct++;
			}
		}
	}
	assert( zeroCountNotInZct == 0 );
}

void MemoryChecker::CheckPools()
{
	const size_t loopEnd = ObjectTable::Size();
	for( size_t i = ObjectTable::NumPermanent; i < loopEnd; i++ ) {
		Ote& ote = *ObjectTable::At( i );
		if( !ote.IsFree() ) {
			Spaces space = ote.HeapSpace();
			if( space == Spaces::Pools ) {
				size_t size = ote.SizeWithTerminator();
				if( size <= ObjectHeap::MaxSmallSize )
					assert( ObjectHeap::IncludesSmall( ote.m_location, size ) );
				else {
					tracelock lock( Trace() );
					Trace()
						<< L"Found large object (size = " << size
						<< L") in space " << (int) space
						<< L": " << &ote << std::endl;
				}
			}
		}
	}
	assert( ObjectHeap::ArePoolsValid() );
}

#endif
