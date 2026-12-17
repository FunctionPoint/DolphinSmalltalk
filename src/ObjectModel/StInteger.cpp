/******************************************************************************

	File: StInteger.cpp

	Description:

	The implementation of class Integer (StInteger.h): the integers made from
	C++ values, which are SmallIntegers where the value fits, else
	LargeIntegers.

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "StLargeInteger.h"

using namespace St;

// Answer a Large or SmallInteger, whichever is the smallest representation
// for the specified signed value
Oop Integer::NewSigned32( int32_t value )
{
	if( IsIntegerValue( value ) )
		return IntegerObjectOf( value );
	else
		return ToOop( LargeInteger::NewFromInt32( value ) );
}

// Answer a Large or SmallInteger, whichever is the smallest representation
// for the specified signed value. If large then the new object already has
// a ref. count of 1.
Oop Integer::NewSigned32WithRef( int32_t value )
{
	if( IsIntegerValue( value ) )
		return IntegerObjectOf( value );
	else {
		LargeIntegerOte* oteNew = LargeInteger::NewFromInt32( value );
		oteNew->m_count = 1;
		return ToOop( oteNew );
	}
}

// Answer a Large or SmallInteger, whichever is the smallest representation
// for the specified unsigned value
Oop Integer::NewUnsigned32( uint32_t value )
{
	if( IsPositiveIntegerValue( value ) )
		return IntegerObjectOf( value );
	else
		// N.B. Answer may have 64-bits!
		return ToOop( LargeInteger::NewFromUint32( value ) );
}

// Answer a Large or SmallInteger, whichever is the smallest representation
// for the specified unsigned value. If a LargeInteger then the new object
// already has a ref. count of 1
Oop Integer::NewUnsigned32WithRef( uint32_t value )
{
	if( IsPositiveIntegerValue( value ) )
		return IntegerObjectOf( value );
	else {
		// N.B. Answer may have 64-bits!
		LargeIntegerOte* oteNew = LargeInteger::NewFromUint32( value );
		oteNew->m_count = 1;
		return ToOop( oteNew );
	}
}

// Answer a Large or SmallInteger, whichever is the smallest representation
// for the specified unsigned value
Oop Integer::NewUIntPtr( uintptr_t value )
{
	if constexpr( sizeof( value ) == sizeof( uint64_t ) )
		return NewUnsigned64( value );
	else
		return NewUnsigned32( static_cast<uint32_t>( value ) );
}

// Answer a Large or SmallInteger, whichever is the smallest representation
// for the specified signed value
Oop Integer::NewIntPtr( intptr_t value )
{
	if constexpr( sizeof( value ) == sizeof( int64_t ) )
		return NewSigned64( value );
	else
		return NewSigned32( static_cast<int32_t>( value ) );
}

// Answer a new Integer instantiated from the 64-bit integer argument.
// The answer is in the most reduced form possible (i.e. it could even be a SmallInteger
Oop Integer::NewUnsigned64( uint64_t ullValue )
{
	if( ullValue <= INT64_MAX )
		return NewSigned64( static_cast<int64_t>( ullValue ) );

	// With the top bit set it needs a third digit, which is zero
	LargeIntegerOte* oteLarge = LargeInteger::NewWithLimbs( 3 );
	*reinterpret_cast<uint64_t*>( oteLarge->m_location->m_digits ) = ullValue;
	oteLarge->BeImmutable();
	return ToOop( oteLarge );
}

// Answer a new Integer instantiated from the 64-bit integer argument.
// The answer is in the most reduced form possible (i.e. it could even be a SmallInteger
Oop Integer::NewSigned64( int64_t value )
{
	if( IsIntegerValue( value ) )
		return IntegerObjectOf( value );

	if( value == static_cast<int32_t>( value ) )
		return ToOop( LargeInteger::NewFromInt32( static_cast<int32_t>( value ) ) );

	return ToOop( LargeInteger::NewFromInt64( value ) );
}
