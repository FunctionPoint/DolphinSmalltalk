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
// for the specified unsigned value
Oop Integer::NewUIntPtr( uintptr_t value )
{
	return NewUnsigned64( value );
}

// Answer a Large or SmallInteger, whichever is the smallest representation
// for the specified signed value
Oop Integer::NewIntPtr( intptr_t value )
{
	return NewSigned64( value );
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

	return ToOop( LargeInteger::NewFromInt64( value ) );
}

// The same, but if the answer is a LargeInteger then the new object already has
// a ref. count of 1, for storing it in an object
Oop Integer::NewSigned64WithRef( int64_t value )
{
	const Oop result = NewSigned64( value );
	if( !IsIntegerObject( result ) )
		FromOop<Ote*>( result )->m_count = 1;
	return result;
}
