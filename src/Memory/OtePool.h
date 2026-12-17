#pragma once

// OtePool.h: a pool of free objects of one kind, kept for reuse (OtePool.cpp).
// The pool is a free list of object table entries that keep their object's
// memory, linked through the object's first field. OtePools has the VM's pools.

#include "ObjectMemory.h"

class OtePool
{
public:
	// Answer an object from the pool, or a new one if it is empty. All the
	// objects of a pool must have the same size, which is at most
	// ObjectHeap::MaxSmallSize. space is the space that makes
	// ObjectMemory::deallocate return the object to the pool. The object's
	// class isn't reference counted, and NewByteObject sets it only for a new
	// object, not for one from the pool.
	BytesOte* NewByteObject( BehaviorOte* classPointer, size_t bytes, Spaces space );
	PointersOte* NewPointerObject( BehaviorOte* classPointer, size_t pointers, Spaces space );

	// Put an object that is no longer used in the pool
	void Deallocate( Ote* ote );

	// Set the size of the objects in the pool
	void ResizeObjects( size_t byteSize );

	// Return the objects to the heap
	void Clear();

#ifdef _DEBUG
	void DumpStats();
#endif

	// The number of objects in the pool
	size_t FreeCount() const;

private:
	// A free object's link to the next one, or nullptr at the end of the list
	static Ote* NextFree( const Ote* ote );
	static void SetNextFree( Ote* ote, Ote* next );

	Ote* m_pFreeList = nullptr;
#ifdef _DEBUG
	size_t m_freeCount = 0;
	// The objects created for the pool, in it or in use
	size_t m_allocatedCount = 0;
#endif
};
