#pragma once

// BytePrimitives.h: the primitives of byte objects (BytePrimitives.cpp)

#include "Primitive.h"

class BytePrimitives
{
public:
	// #replaceBytesOf:from:to:startingAt:, copying from the receiver, a byte
	// object or (Indirect) an ExternalAddress, into the argument, a byte object
	// or an ExternalAddress
	static Oop* ReplaceBytes( Oop* const sp, primargcount_t argCount );
	static Oop* IndirectReplaceBytes( Oop* const sp, primargcount_t argCount );

	// ByteArray>>#=: the argument must be of the receiver's class
	static Oop* Equal( Oop* const sp, primargcount_t argCount );

	// #hash of byte objects, strings and LargeIntegers. Strings hash their
	// UTF-8 encoding, so equal strings of different classes hash alike.
	static Oop* Hash( Oop* const sp, primargcount_t argCount );

	// The hash of a run of bytes, used by Hash (and exported to the image under
	// the same name)
	static uint32_t HashBytes( const uint8_t* bytes, size_t len );
};
