#pragma once

// GarbageCollector.h: the garbage collector (GarbageCollector.cpp). Reference
// counting frees most objects as soon as they are no longer used; the collector
// finds the others, which refer to each other in a circle or whose count
// overflowed. It marks the objects that can be reached from the roots along
// strong references, and frees the rest, or queues them for finalization if they
// want that. The fields of weak objects that referred to them get the corpse
// object instead. A static class.

#include "ObjectMarker.h"
#include "ObjectMemory.h"

class GarbageCollector
{
public:
	// How to collect, as the image passes it to the primitive
	enum Flags {
		Normal,
		NoWeakness // Treat weak references as strong ones
	};

	// Collect garbage. sp is the active process's stack pointer, up to which the
	// process must be sized (Interpreter::ResizeActiveProcess).
	static void Collect( uintptr_t flags, Oop* const sp );

	// Collect garbage, then move the last entries of the object table into the
	// free ones, and shrink the table. This changes the addresses by which
	// objects are known, so everything in the VM that holds one updates it with
	// UpdateOop (Interpreter::OnCompact). Answers the number of objects.
	static size_t Compact( Oop* const sp );

	// Mark an object that the VM refers to, and all that can be reached from it
	// (Interpreter::MarkRoots, which Collect and Compact call)
	static void MarkRoot( Ote* ote );

	// Update a pointer to an object table entry that may have moved. Only valid
	// during a compaction, when an old entry is free and has the address of the
	// new one as its location.
	template <class T>
	static void UpdateOop( T*& ote )
	{
		if( ote->IsFree() ) {
			ote = reinterpret_cast<T*>( ote->m_location );
			assert( !ote->IsFree() );
			assert( ObjectMemory::IsValidOop( ToOop( ote ) ) );
		}
	}

	// The same for a reference held in an object
	template <class T>
	static void UpdateOop( OteRef<T>& ote )
	{
		T* p = ote;
		UpdateOop( p );
		ote = p;
	}

private:
	static void ReclaimInaccessibleObjects( uintptr_t flags );

	// Mark the object and every unmarked object that can be reached from it
	// along strong references, even if the object is marked already
	static void MarkAccessibleFrom( Ote* ote );

	// Move the last entries of the object table into the free ones, leaving the
	// new address in the old entry. Answers the first free entry.
	static Ote* MoveEntries();
	// Update the class and fields of an object whose entry is in its final place
	static void UpdateObject( Ote* ote );

	// Tested against an object's flags to see whether it is weak: 0 if weak
	// references count as strong. Set for each collection.
	static uint8_t m_weaknessMask;
	static ObjectMarker m_marker;
};
