#pragma once

// SearchPrimitives.h: the primitives that search an object for an element or
// a substring (SearchPrimitives.cpp). They use no interpreter state.

#include "Primitive.h"

class SearchPrimitives
{
public:
	// Object>>#basicIdentityIndexOf:from:to:,
	// ArrayedCollection>>#nextIdentityIndexOf:from:to: (the index of the next
	// element identical to the argument in the indexed fields between two
	// indices, or 0)
	static Oop* NextIndexOfFromTo( Oop* const sp, primargcount_t argCount );

	// String>>#findString:startingAt: (the index of the first occurrence of a
	// string of the receiver's class, or 0)
	static Oop* StringSearch( Oop* const sp, primargcount_t argCount );
};
