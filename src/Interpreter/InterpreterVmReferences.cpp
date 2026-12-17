/******************************************************************************

	File: InterpreterVmReferences.cpp

	Description:

	Interpreter methods to maintain VM reference table

******************************************************************************/

#include "pch.h"
#include "Ist.h"
#include "Interpreter.h"
#include "ObjectTable.h"
#include "ProcessScheduler.h"
#include "WindowBridge.h"
#include "VirtualMachine.h"

// Smalltalk classes
#include "StArray.h"
#include "OverlappedCall.h"

using namespace St;

///////////////////////////////////////////////////////////////////////////////
//
// Routines to provide generic support for references to objects from the VM
//
// The algorithm uses a linked list of free slots for adding a reference, but
// with a serial search on dereferencing. This would be better replaced with
// a hash table implementation using the identity hash of the object
// TODO: Replace with hash table implementation

#ifdef _DEBUG

Oop* Interpreter::m_pVmRefs = 0;
SmallInteger Interpreter::m_nMaxVmRefs = 0;
SmallInteger Interpreter::m_nFreeVmRef = -1;

// Add a reference to an object in use by the VM by storing it in an array reserved
// for the purpose, which is itself reference from the special VmPointers root object
void Interpreter::AddVmReference( Oop object )
{
	if( !IsIntegerObject( object ) )
		AddVmReference( FromOop<Ote*>( object ) );
}

// Add a reference to an object in use by the VM by storing it in an array reserved
// for the purpose, which is itself reference from the special VmPointers root object
void Interpreter::AddVmReference( Ote* pOte )
{
	// Don't store ref's to objects which don't need ref. counting
	if( !ObjectTable::IsPermanent( pOte ) ) {
		if( m_nFreeVmRef >= m_nMaxVmRefs ) {
			// Need to grow the array
			m_nFreeVmRef = m_nMaxVmRefs;
			m_nMaxVmRefs += vmRefsGrowth;
			m_pVmRefs = ( (Array*) ObjectMemory::Resize( (PointersOte*) Pointers.VmReferences, m_nMaxVmRefs, false ) )->m_elements;
			for( SmallInteger i = m_nFreeVmRef; i < m_nMaxVmRefs; i++ )
				m_pVmRefs[ i ] = IntegerObjectOf( i + 1 );
		}
		const SmallInteger empty = m_nFreeVmRef;
		const Oop oopNextEmpty = m_pVmRefs[ empty ];
		assert( IsIntegerObject( oopNextEmpty ) );
		m_nFreeVmRef = IntegerValueOf( oopNextEmpty );
		m_pVmRefs[ empty ] = ToOop( pOte );
		pOte->CountUp();
	}
	// Interpreter::CheckReferences();
}

// Remove ref. to previously registered object.
// N.B. Assumes that
void Interpreter::RemoveVmReference( Oop object )
{
	if( !IsIntegerObject( object ) )
		RemoveVmReference( FromOop<Ote*>( object ) );
}

// Remove ref. to previously registered object.
// N.B. Assumes that
void Interpreter::RemoveVmReference( Ote* pOte )
{
	if( !ObjectTable::IsPermanent( pOte ) ) {
		for( auto i = 0; i < m_nMaxVmRefs; i++ ) {
			if( m_pVmRefs[ i ] == ToOop( pOte ) ) {
				ASSERT( !IsIntegerObject( m_pVmRefs[ i ] ) );

				// Link onto the front of the free list
				m_pVmRefs[ i ] = IntegerObjectOf( m_nFreeVmRef );
				m_nFreeVmRef = i;

				break;
			}
		}
		pOte->CountDown();
	}
	// Interpreter::CheckReferences();
}

///////////////////////////////////////////////////////////////////////////////
//

//========================
// ReincrementVmReferences
//========================
// MemoryChecker::CheckReferences(), in DEBUG version, clears then re-increments the reference counts of all
// accessible objects. This function is called to re-increment the reference count of the objects to which
// the VM holds a strong reference
//
void Interpreter::ReincrementVmReferences()
{
	// VM holds onto an array into which it stores objects which it is
	// currently referencing from outside the Smalltalk world, this array
	// is one of the root objects used for garbage collection, but its own
	// count must be artificially maintained during a check references
	// this is achieved through the overflow of the counts of all objects
	// in the global pointers structure (see below)

	ProcessScheduler::ReincrementReferences();
	VirtualMachine::Current().Windows().ReincrementReferences(); // Window currently under construction or nil

	OverlappedCall::ReincrementProcessReferences();

	ObjectMemory::AddVmRefs();
}
#endif
