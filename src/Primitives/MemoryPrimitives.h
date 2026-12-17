#pragma once

// MemoryPrimitives.h: the primitives that query the object memory, collect
// garbage, change references throughout the object memory, or take objects from
// the finalization queues (MemoryPrimitives.cpp). AllReferences,
// CollectGarbage and Compact use the interpreter's registers, as what is above
// the top of the active process's stack doesn't count as a reference.

#include "Primitive.h"

class MemoryPrimitives
{
public:
	// Behavior>>#primAllInstances, #primAllSubinstances
	static Oop* AllInstances( Oop* const sp, primargcount_t argCount );
	static Oop* AllSubinstances( Oop* const sp, primargcount_t argCount );

	// Object>>#allReferences: (the objects that refer to the receiver,
	// including weak references if the argument is true)
	static Oop* AllReferences( Oop* const sp, primargcount_t argCount );

	// MemoryManager>>#primInstanceStats: (the number of instances of each
	// class, and the memory they use)
	static Oop* InstanceCounts( Oop* const sp, primargcount_t argCount );

	// MemoryManager>>#objectCount
	static Oop* ObjectCount( Oop* const sp, primargcount_t argCount );

	// MemoryManager>>#primCollectGarbage: (the argument is the GC flags; may
	// switch processes)
	static Oop* CollectGarbage( Oop* const sp, primargcount_t argCount );

	// MemoryManager>>#primCompact (collect garbage and compact the object
	// table, which changes the Oops of objects, and answer the number of Oops
	// left; may switch processes)
	static Oop* Compact( Oop* const sp, primargcount_t argCount );

	// Object>>#oneWayBecome: (replace every reference to the receiver with
	// one to the argument)
	static Oop* OneWayBecome( Oop* const sp, primargcount_t argCount );

	// MemoryManager>>#dequeueForFinalization (the next object to finalize,
	// or nil)
	static Oop* DequeueForFinalization( Oop* const sp, primargcount_t argCount );

	// MemoryManager>>#dequeueBereavementInto: (the next bereaved weak object
	// and the number of its lost references, put into the argument, a
	// 2-element Array; answers whether there was one)
	static Oop* DequeueBereaved( Oop* const sp, primargcount_t argCount );
};
