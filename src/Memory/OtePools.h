#pragma once

// OtePools.h: the pools of free objects that the VM recycles rather than
// returning them to the heap (OtePools.cpp), one for each kind of object it
// creates most often: 4-byte objects (Dwords), 8-byte objects (Qwords), Floats,
// Contexts and BlockClosures. A pool is a free list of object table entries that keep their
// object's memory, linked through the object's first field.

#include "OtePool.h"

class OtePools
{
public:
	// Answer a new 4-byte object holding value, from the Dwords pool. Its class,
	// which isn't reference counted, can be any class of byte objects.
	static BytesOte* NewUint32( uint32_t value, BehaviorOte* classPointer );

	// The same for an 8-byte object, from the Qwords pool
	static BytesOte* NewUint64( uint64_t value, BehaviorOte* classPointer );

	// Return the pooled objects to the heap: before a compaction, and when the
	// object memory shuts down
	static void Clear();

	// The number of objects in all the pools
	static size_t FreeCount();

#ifdef _DEBUG
	// Not called by the VM: call it from the debugger to see the statistics
	static void DumpStats();
#endif

	// The pools
	static OtePool& Dwords();
	static OtePool& Qwords();
	static OtePool& Floats();
	static OtePool& Contexts();
	static OtePool& Blocks();

private:
	static OtePool m_dwords;
	static OtePool m_qwords;
	static OtePool m_floats;
	static OtePool m_contexts;
	static OtePool m_blocks;
};
