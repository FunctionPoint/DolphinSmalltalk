#pragma once

// ObjectMarker.h: marks the objects that can be reached from others
// (ObjectMarker.cpp), for the garbage collector. Most of that time goes to
// waiting for memory, as the next object is seldom in the processor's cache, so
// several threads can share the work: each has a stack of objects to visit, and
// one that runs out of work gets half of another's stack.

#include "ObjectMemory.h"

#include <atomic>
#include <condition_variable>

class ObjectMarker
{
public:
	// Start a collection, after ObjectMemory::NextMark. Weak references count as
	// strong ones if weaknessMask is 0 (GarbageCollector::m_weaknessMask).
	void Start( uint8_t weaknessMask );

	// Mark an object, if it isn't yet, and remember to visit it
	void Add( Ote* ote );
	// The same, but visit the object even if it is marked already, since objects
	// it refers to may have lost their mark again (GarbageCollector takes it from
	// those that it finalizes)
	void AddAlways( Ote* ote );

	// Visit the objects that were added, and mark and visit every unmarked
	// object that can be reached from them along strong references. Only worth
	// doing in parallel if there are many.
	void Mark();
	void MarkInParallel();

	// Free the memory if it grew large in this collection
	void Finish();

private:
	// Objects that are marked, but whose class and fields haven't been visited
	// yet
	using Stack = std::vector<Oop>;

	// Visit the objects in the stack, and all that are found from there, until
	// no thread has any left
	void Work( Stack& stack );
	void Add( Ote* ote, Stack& stack );
	// The number of fields of the object to mark from
	size_t StrongPointerCount( const Ote* ote ) const;

	// Hand over half of the stack to a thread that has no work
	void ShareWork( Stack& stack );
	// Get work from another thread, if need be after waiting until there is some.
	// Answers false if all threads have finished.
	bool TakeWork( Stack& stack );
	// To be called after a change to m_waiting or m_shared, with m_mutex locked
	void UpdateWanted();

	// Tested against an object's flags to see whether it is weak
	uint8_t m_weaknessMask = 0;
	// The value of the mark bit in the flags of a marked object
	uint8_t m_currentMark = 0;
	// The stack of the first thread, empty between markings. Its memory is kept
	// unless it grew large.
	Stack m_stack;

	std::mutex m_mutex;
	std::condition_variable m_workShared;
	// Work that was handed over, and not taken yet
	std::vector<Stack> m_shared;
	size_t m_threadCount = 1;
	size_t m_waiting = 0;
	bool m_finished = false;
	// The number of waiting threads that there is no shared work for yet
	std::atomic<size_t> m_wanted = 0;
};
