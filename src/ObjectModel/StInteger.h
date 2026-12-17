#pragma once

/******************************************************************************

	File: StInteger.h

	Description:

	VM representation of Smalltalk class Integer. LargeInteger is in
	StLargeInteger.h.

	N.B. The class here defined is well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StMagnitude.h"

namespace St {
class Integer : public Number
{
public:
	// Various constructors
	static Oop NewSigned32( int32_t value );
	static Oop NewSigned32WithRef( int32_t value );
	static Oop NewUnsigned32( uint32_t value );
	static Oop NewUnsigned32WithRef( uint32_t value );
	static Oop NewSigned64( int64_t value );
	static Oop NewUnsigned64( uint64_t value );
	static Oop NewIntPtr( intptr_t value );
	static Oop NewUIntPtr( uintptr_t value );
};
} // namespace St
