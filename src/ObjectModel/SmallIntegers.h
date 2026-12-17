#pragma once

// SmallIntegers.h: SmallIntegers as object pointers. A SmallInteger has no
// object of its own: its value is in the Oop, shifted left by one bit, with the
// lowest bit set. That bit is clear in the Oop of a real object, which is the
// offset of its object table entry (OteRef.h). Shared by the VM and the
// compiler.

#include <concepts>
#include <cstdint>
#include <type_traits>

// An object pointer: an object reference, or a SmallInteger. 4 bytes, the image
// format's, also on x64.
typedef uint32_t Oop;

// A value known to be representable as a Smalltalk SmallInteger (31-bit two's
// complement); the size of an Oop.
typedef int32_t SmallInteger;
typedef uint32_t SmallUinteger;

// The range of SmallInteger values (31 bits, two's complement)
constexpr SmallInteger MinSmallInteger = -0x40000000;
constexpr SmallInteger MaxSmallInteger = 0x3FFFFFFF;

// Is the object a SmallInteger?
constexpr bool IsIntegerObject( Oop objectPointer )
{
	return ( objectPointer & 1 ) != 0;
}

// The same for a pointer to an object table entry, which may be a SmallInteger
// in disguise
inline bool IsIntegerObject( const void* objectPointer )
{
	return ( reinterpret_cast<uintptr_t>( objectPointer ) & 1 ) != 0;
}

// The SmallInteger with a value, which must be in range. Any integer type, so
// that a size or a count (a size_t) can be passed as it is.
template <std::integral I>
constexpr Oop IntegerObjectOf( I value )
{
	return static_cast<Oop>( ( static_cast<SmallInteger>( value ) << 1 ) | 1 );
}

// Some SmallIntegers as Oops
constexpr Oop MinusOnePointer = IntegerObjectOf( -1 );
constexpr Oop ZeroPointer = IntegerObjectOf( 0 );
constexpr Oop OnePointer = IntegerObjectOf( 1 );

// The value of a SmallInteger
constexpr SmallInteger IntegerValueOf( Oop objectPointer )
{
	return static_cast<SmallInteger>( objectPointer ) >> 1;
}

// Is the value in the range of SmallIntegers? Any integer type, so that a wider
// value isn't narrowed before it is checked.
template <std::integral I>
constexpr bool IsIntegerValue( I value )
{
	if constexpr( std::is_signed_v<I> )
		return static_cast<int64_t>( value ) >= MinSmallInteger && static_cast<int64_t>( value ) <= MaxSmallInteger;
	else
		return static_cast<uint64_t>( value ) <= static_cast<uint64_t>( MaxSmallInteger );
}

// Is the unsigned value in the range of SmallIntegers?
template <std::unsigned_integral U>
constexpr bool IsPositiveIntegerValue( U value )
{
	return static_cast<uint64_t>( value ) <= static_cast<uint64_t>( MaxSmallInteger );
}
