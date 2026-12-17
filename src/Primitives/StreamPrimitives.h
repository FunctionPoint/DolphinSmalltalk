#pragma once

// StreamPrimitives.h: the Stream primitives (StreamPrimitives.cpp). They work
// on a positionable stream over an Array, a String or a ByteArray, and fail on
// other collections, leaving those to the Smalltalk code.

#include "Primitive.h"

class StreamPrimitives
{
public:
	// #next, reading a whole Character from a String (assembled from several
	// code units if need be), and #basicNext, reading a single element (a code
	// unit, as an Integer, from a String)
	static Oop* Next( Oop* const sp, primargcount_t argCount );
	static Oop* BasicNext( Oop* const sp, primargcount_t argCount );

	// #nextSDWORD: the next 4 bytes of a ByteArray as a signed 32-bit integer
	static Oop* NextInt32( Oop* const sp, primargcount_t argCount );

	// #nextPut:, writing a Character into a String (encoded as the String's
	// encoding requires), and #basicNextPut:, writing a single element (an
	// Integer code unit into a String)
	static Oop* NextPut( Oop* const sp, primargcount_t argCount );
	static Oop* BasicNextPut( Oop* const sp, primargcount_t argCount );

	// #nextPutAll:
	static Oop* NextPutAll( Oop* const sp, primargcount_t argCount );

	// #atEnd
	static Oop* AtEnd( Oop* const sp, primargcount_t argCount );
};
