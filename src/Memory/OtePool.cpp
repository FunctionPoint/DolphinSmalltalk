/******************************************************************************

	File: OtePool.cpp

	Description:

	A pool of free objects kept for reuse (class OtePool, OtePool.h)

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "OtePool.h"

using namespace St;

BytesOte* OtePool::NewByteObject( BehaviorOte* classPointer, size_t bytes, Spaces space )
{
	BytesOte* ote = reinterpret_cast<BytesOte*>( m_pFreeList );
	if( ote ) {
#ifdef _DEBUG
		m_freeCount--;
#endif
		// Remove any immutability flag that might have been left by the last user of the OTE
		ote->BeMutable();

		m_pFreeList = NextFree( m_pFreeList );

		// N.B. Must be added to Zct if pushed on stack, otherwise no hope of recovery until next mark-sweep
	} else {
		// We don't need to ref. count the class, so use the basic instantiation method for byte objects
		ote = ObjectMemory::NewByteObject<false, false>( classPointer, bytes );
#ifdef _DEBUG
		m_allocatedCount++;
#endif

		// It MUST be the case that all pooled objects can reside in pool space
		ASSERT( ote->HeapSpace() == Spaces::Pools );
	}

	ote->m_flags = ObjectMemory::FlagsFor( space );
	ASSERT( !ote->IsFree() );
	ASSERT( !ote->IsPointers() );
	ASSERT( ote->HeapSpace() == space );
	ASSERT( ObjectMemory::HasCurrentMark( ote ) );
	ASSERT( ote->m_count == 0 );
	ASSERT( !ote->IsImmutable() );

	return ote;
}

PointersOte* OtePool::NewPointerObject( BehaviorOte* classPointer, size_t pointers, Spaces space )
{
	PointersOte* ote = reinterpret_cast<PointersOte*>( m_pFreeList );
	if( ote ) {
#ifdef _DEBUG
		m_freeCount--;
#endif

		m_pFreeList = NextFree( m_pFreeList );

		// New objects are not added to the ZCT until they are pushed on the stack

		// Note that it is assumed that the class is sticky and does not require ref. counting
		ote->m_oteClass = classPointer;
	} else {
		// We don't need to ref. count the class, so use the basic instantiation method for pointer objects
		ote = ObjectMemory::NewPointerObject( classPointer, pointers );
#ifdef _DEBUG
		m_allocatedCount++;
#endif

		// It MUST be the case that all pooled objects can reside in pool space
		ASSERT( ote->HeapSpace() == Spaces::Pools );
	}

	ote->m_flags = ObjectMemory::FlagsFor( space );
	ASSERT( !ote->IsFree() );
	ASSERT( ote->IsPointers() );
	ASSERT( ote->HeapSpace() == space );
	ASSERT( ObjectMemory::HasCurrentMark( ote ) );
	ASSERT( ote->m_count == 0 );

	return ote;
}

void OtePool::Deallocate( Ote* ote )
{
	SetNextFree( ote, m_pFreeList );
	m_pFreeList = ote;

	// Free blocks are marked as free so ignored by GC, but not put on free list
	ote->BeFree();

#ifdef _DEBUG
	m_freeCount++;
#endif
}

void OtePool::ResizeObjects( size_t byteSize )
{
	Ote* ote = m_pFreeList;
	while( ote ) {
		ote->SetSize( byteSize );
		ote = NextFree( ote );
	}
}

void OtePool::Clear()
{
	while( m_pFreeList ) {
		Ote* ote = m_pFreeList;
		ote->BeAllocated();

		// All objects on the free list originated from pool space, so we need to
		// send them back there
		ote->m_flags.space = static_cast<space_t>( Spaces::Pools );

		m_pFreeList = NextFree( ote );
		ObjectMemory::Deallocate( ote );
	}

#ifdef _DEBUG
	ASSERT( m_freeCount <= m_allocatedCount );
	m_allocatedCount -= m_freeCount;
	m_freeCount = 0;
#endif
}

size_t OtePool::FreeCount() const
{
#ifdef _DEBUG
	return m_freeCount;
#else
	size_t nFree = 0;
	Ote* ote = m_pFreeList;
	while( ote ) {
		nFree++;
		ote = NextFree( ote );
	}
	return nFree;
#endif
}

Ote* OtePool::NextFree( const Ote* ote )
{
	// The first field is the Oop of the next object, or 0 at the end of the list
	const Oop next = static_cast<VariantObject*>( ote->m_location )->m_fields[ 0 ];
	return next != 0 ? FromOop<Ote*>( next ) : nullptr;
}

void OtePool::SetNextFree( Ote* ote, Ote* next )
{
	static_cast<VariantObject*>( ote->m_location )->m_fields[ 0 ] = next != nullptr ? ToOop( next ) : 0;
}

#ifdef _DEBUG
void OtePool::DumpStats()
{
	tracelock lock( Trace() );
	Trace() << L"OtePool(" << this << L"): total " << std::dec << m_allocatedCount << ", free " << m_freeCount << std::endl;
}
#endif
