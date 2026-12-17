/******************************************************************************

	File: ObjectMemoryDeallocation.cpp

	Description:

	Freeing objects, or queueing them for finalization (members of class
	ObjectMemory)

******************************************************************************/

#include "pch.h"
#include "Ist.h"
#include "ObjectMemory.h"
#include "Interpreter.h"
#include "OtePools.h"
#include "ObjectHeap.h"
#include "ObjectTable.h"
#include "FinalizationQueues.h"
#include "VirtualMachine.h"

// Smalltalk classes
#include "StMemoryManager.h"
#include "StVirtualObject.h"
#include "ObjectPrinter.h"

using namespace St;

///////////////////////////////////////////////////////////////////////////////
//	Methods

///////////////////////////////////////////////////////////////////////////////
// Prevent inline expansion of this routine in private count down and elsewhere
// #pragma auto_inline(off)

void ObjectMemory::Deallocate( Ote* ote )
{
#ifdef _DEBUG
	ASSERT( !ote->IsFree() );
	if( ExecutionTrace::Level() ) {
		tracelock lock( Trace() );
		Trace() << ote << L" (" << std::hex << (uintptr_t) ote << L"), refs " << std::dec << (int) ote->m_count << L", is being deallocated" << std::endl;
	}
#endif

	ASSERT( !ObjectTable::IsPermanent( ote ) );
	// We can have up to 256 different destructors (8 bits)
	switch( ote->HeapSpace() ) {
	case Spaces::Normal:
		ObjectHeap::FreeLarge( ote->m_location );
		ObjectTable::FreeEntry( ote );
		break;

	case Spaces::Virtual:
		ObjectHeap::FreeVirtual( ote->m_location );
		ObjectTable::FreeEntry( ote );
		break;

	case Spaces::Blocks:
		OtePools::Blocks().Deallocate( ote );
		break;

	case Spaces::Contexts:
		// Return it to the interpreter's free list of contexts
		OtePools::Contexts().Deallocate( ote );
		break;

	case Spaces::Dwords:
		OtePools::Dwords().Deallocate( ote );
		break;

	case Spaces::Qwords:
		OtePools::Qwords().Deallocate( ote );
		break;

	case Spaces::Floats:
		OtePools::Floats().Deallocate( ote );
		break;

	case Spaces::Pools: {
		size_t size = ote->SizeWithTerminator();
		assert( size <= ObjectHeap::MaxSmallSize );
		ObjectHeap::FreeSmall( ote->m_location, size );
		ObjectTable::FreeEntry( ote );
	} break;

	default:
		ASSERT( false );
		__assume( false );
	}
}

// Return to default setting
// #pragma auto_inline(on)

// Entry point from the normal count down mechanism - not used from GC as that queues many objects
// which could generate a large number of async. signals to the same semaphore
void ObjectMemory::Finalize( Ote* ote )
{
#ifdef _DEBUG
	{
		if( abs( ExecutionTrace::Level() ) > 1 ) {
			tracelock lock( Trace() );
			Trace() << L"Finalizing " << ote << L"\n";
		}
	}
#endif

	MemoryManager* memMan = GetMemoryManager();
	VirtualMachine::Current().Finalization().QueueForFinalization( ote, (SmallUinteger) IntegerValueOf( memMan->m_hospiceHighWater ) );
}

namespace {
// The objects whose counts have dropped to zero while freeing, which are still
// to be freed, and the capacity above which its memory is released afterwards
// (in Oops)
std::vector<Oop> unreferenced;
constexpr size_t MaxRetainedUnreferencedCapacity = 1024 * 1024;

// Count down a reference from an object being freed, and push the referenced
// object if that was its last reference
__forceinline void CountDownFromFreed( Ote* ote )
{
	if( ote->DecRefs() )
		unreferenced.push_back( ToOop( ote ) );
}
}

__forceinline void ObjectMemory::FreeOne( Ote* ote )
{
	assert( !ObjectTable::IsPermanent( ote ) );
	assert( !ote->IsFree() );
	assert( ote->m_count == 0 );

	if( !ote->IsFinalizable() ) {
		// The class first, as it is held in the entry
		CountDownFromFreed( reinterpret_cast<Ote*>( ote->m_oteClass.get() ) );

		if( ote->IsPointers() ) {
			const auto lastPointer = ote->WordSize();
			const Oop* pFields = reinterpret_cast<const Oop*>( ote->m_location );
			for( auto i = ObjectHeaderSize; i < lastPointer; i++ ) {
				const Oop fieldPointer = pFields[ i ];
				if( !IsIntegerObject( fieldPointer ) )
					CountDownFromFreed( FromOop<Ote*>( fieldPointer ) );
			}
		}

		Deallocate( ote );
	} else {
		Finalize( ote );
		ote->BeUnfinalizable();
	}
}

void ObjectMemory::FreeUnreferenced( Ote* rootOte )
{
	assert( !IsIntegerObject( rootOte ) );

	// Not recursive, so that freeing a long chain of objects can't overflow the
	// C stack: an object is freed at once, and the objects that it was the last
	// to refer to wait on the unreferenced stack. Each is pushed once, when its
	// count drops to zero. Most objects leave nothing to free.
	FreeOne( rootOte );
	if( unreferenced.empty() )
		return;

	do {
		Ote* ote = FromOop<Ote*>( unreferenced.back() );
		unreferenced.pop_back();
		FreeOne( ote );
	} while( !unreferenced.empty() );

	if( unreferenced.capacity() > MaxRetainedUnreferencedCapacity )
		std::vector<Oop>().swap( unreferenced );
}

void ObjectMemory::DeallocateByteObject( Ote* ote )
{
	ASSERT( ote->IsBytes() );
	Deallocate( ote );
}
