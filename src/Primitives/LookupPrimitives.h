#pragma once

// LookupPrimitives.h: the primitives of the method lookup and its cache
// (LookupPrimitives.cpp). They use no interpreter state.

#include "Primitive.h"

class LookupPrimitives
{
public:
	// Behavior>>#lookupMethod: (the method the receiver's instances run for
	// a selector, or nil; uses, but doesn't update, the method cache)
	static Oop* LookupMethod( Oop* const sp, primargcount_t argCount );

	// Behavior>>#flushCache (empties the whole method cache)
	static Oop* FlushCache( Oop* const sp, primargcount_t argCount );
};
