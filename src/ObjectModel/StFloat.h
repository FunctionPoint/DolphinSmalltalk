#pragma once

/******************************************************************************

	File: StFloat.h

	Description:

	VM representation of Smalltalk Float class (N.B. double precision).

	N.B. The class here defined is well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StMagnitude.h"
#include <bit>

#pragma pack( push, 4 )

__forceinline bool IsNaN( double d )
{
	return ( *reinterpret_cast<uint64_t*>( &d ) & 0x7FFFFFFFFFFFFFFF ) > 0x7FF0000000000000;
}

// A double is finite unless all the bits of its exponent are set (an infinity
// or a NaN)
__forceinline constexpr bool IsFinite( double d )
{
	return ( std::bit_cast<uint64_t>( d ) & 0x7FF0000000000000 ) != 0x7FF0000000000000;
}

namespace St {
// Float is a variable Byte subclass of Number, though it is always 8 bytes long
class Float : public Number
{
public:
	double m_fValue;

	static FloatOte* New();
	static FloatOte* New( double fValue );

	__forceinline bool IsNaN() const
	{
		return ::IsNaN( m_fValue );
	}
};
} // namespace St

#pragma pack( pop )
