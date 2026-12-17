/******************************************************************************

	File: StLargeInteger.cpp

	Description:

	The implementation of class LargeInteger (StLargeInteger.h).

	These differ from standard ST-80 in that Dolphin represents LargeIntegers
	in two's complement representation with a 4-byte (uint32_t) granularity, i.e
	LargeIntegers are 4, 8, 12, 16, etc bytes long.

	The use of x4 two's complement has certain implications:
	- External interfacing is easier, since the representation of Integers up
	to 64-bits long is the same as that expected by Win32 (i.e. a LARGE_INTEGER
	looks the same as the same valued LargeInteger).
	- Only a single class, LargeInteger, is required.
	- Certain ops. can be performed more quickly using 64-bit arithmetic with
	32-bit operands.
	- 4-byte 2's complement LargeIntegers cannot represent the same range of
	Integers as 4-byte sign-magnitude LargeIntegers, so some Integer values
	will be larger. However, such numbers are unusual.
	- Multi-precision arithmetic on 2's complement numbers is more tricky than
	sign-magnitude, if only because Knuth doesn't provide code!

	N.B. Some of the algorithms herein are not optimal, but compared to the
	Smalltalk implementations the speed difference is so remarkable, that I don't
	think we need worry about that for now.

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "OtePools.h"
#include "StLargeInteger.h"

using namespace St;

#ifdef _DEBUG
#define MASK_DWORD( op ) ( ( op ) & 0xFFFFFFFF ) /* avoid error when converting to smaller type */
#else
#define MASK_DWORD( op ) ( op )
#endif
// This cast sequence can allow the compiler to generate more efficient code (avoids the need for an arithmetic shift)
#define /*int32_t*/ HighSLimb( /*int64_t*/ op ) ( ( (LARGE_INTEGER*) &op )->HighPart )
#define /*uint32_t*/ HighULimb( /*int64_t*/ op ) ( ( (ULARGE_INTEGER*) &op )->HighPart )
#define /*uint32_t*/ LowLimb( /*int64_t*/ op ) ( static_cast<uint32_t>( MASK_DWORD( op ) ) )

// Answer the sign bit of the argument
inline static int32_t SignBitOf( int32_t signedInt )
{
	return signedInt >> 31;
}

inline static uint32_t HighBit( uint32_t value )
{
	unsigned long index;
	return _BitScanReverse( &index, value ) ? index + 1 : 0;
}

LargeIntegerOte* LargeInteger::NewWithLimbs( size_t limbs )
{
	return reinterpret_cast<LargeIntegerOte*>( ObjectMemory::NewByteObject<false, true>( Pointers.ClassLargeInteger, limbs * sizeof( uint32_t ) ) );
}

bool LargeInteger::IsInt64( const LargeIntegerOte* oteLi )
{
	return oteLi->WordSize() <= 2;
}

int64_t LargeInteger::Int64Value( const LargeIntegerOte* oteLi )
{
	assert( IsInt64( oteLi ) );
	const uint32_t* digits = oteLi->m_location->m_digits;
	return oteLi->WordSize() == 2
			   ? *reinterpret_cast<const int64_t*>( digits )
			   : static_cast<int32_t>( digits[ 0 ] );
}

void LargeInteger::DeallocateIntermediateResult( LargeIntegerOte* liOte )
{
	Ote* ote = reinterpret_cast<Ote*>( liOte );

	assert( ote->m_count == 0 );
	assert( !ote->IsFree() );
	// If its in the Zct, then it must be on the stack.
	assert( !ZeroCountTable::Includes( ote ) );

	ObjectMemory::DeallocateByteObject( ote );
}

Oop LargeInteger::NormalizeIntermediateResult( LargeIntegerOte* oteLi )
{
	assert( !ZeroCountTable::Includes( reinterpret_cast<Ote*>( oteLi ) ) );
	Oop oopNormalized = LargeInteger::Normalize( oteLi );
	if( ToOop( oteLi ) != oopNormalized )
		DeallocateIntermediateResult( oteLi );
	return oopNormalized;
}

Oop LargeInteger::NormalizeIntermediateResult( Oop integerPointer )
{
	Oop oopNormalized;
	if( IsIntegerObject( integerPointer ) )
		oopNormalized = integerPointer;
	else
		oopNormalized = LargeInteger::NormalizeIntermediateResult( FromOop<LargeIntegerOte*>( integerPointer ) );
	return oopNormalized;
}

void LargeInteger::DeallocateIntermediateResult( Oop oopResult )
{
	if( !IsIntegerObject( oopResult ) )
		LargeInteger::DeallocateIntermediateResult( FromOop<LargeIntegerOte*>( oopResult ) );
}

int32_t LargeInteger::SignDigit( const LargeIntegerOte* oteLi ) const
{
	return static_cast<int32_t>( m_digits[ oteLi->WordSize() - 1 ] );
}

int32_t LargeInteger::Sign( const LargeIntegerOte* oteLi ) const
{
	return 1 | ( SignDigit( oteLi ) >> 31 );
}

int32_t LargeInteger::SignBit( const LargeIntegerOte* oteLi ) const
{
	return SignDigit( oteLi ) >> 31;
}

/******************************************************************************
 *
 * Primitive helper functions
 *
 * Mose of these can be exported for direct use too.
 *
 ******************************************************************************/

// Answer a new Integer instantiated from the 32-bit positive integer argument.
// The answer is not necessarily in the most reduced form possible (i.e. even if the
// value would fit in a SmallInteger, this routine will still answer a LargeInteger).
LargeIntegerOte* LargeInteger::NewFromInt32( int32_t value )
{
	LargeIntegerOte* oteR = reinterpret_cast<LargeIntegerOte*>( OtePools::NewUint32( value, Pointers.ClassLargeInteger ) );
	oteR->BeImmutable();
	return oteR;
}

// Answer a new Integer instantiated from the 32-bit positive integer argument.
// The answer is not necessarily in the most reduced form possible (i.e. even if the
// value would fit in a SmallInteger, this routine will still answer a LargeInteger).
LargeIntegerOte* LargeInteger::NewFromUint32( uint32_t value )
{
	// With the top bit set it would be negative in 32 bits
	return static_cast<int32_t>( value ) < 0
			   ? NewFromInt64( value )
			   : NewFromInt32( static_cast<int32_t>( value ) );
}

LargeIntegerOte* LargeInteger::NewFromInt64( int64_t value )
{
	LargeIntegerOte* oteLarge = reinterpret_cast<LargeIntegerOte*>( OtePools::NewUint64( value, Pointers.ClassLargeInteger ) );
	oteLarge->BeImmutable();
	return oteLarge;
}

///////////////////////////////////////////////////////////////////////////////
// Integer normalization
//
// Answer the receiver in its minimal representation.
//
// This is achieved by removing all leading sign digits which are redundant,
// and shrinking to a SmallInteger is possible.
// It looks quite complicated, but it's not really. Most of the complexity
// comes from trying to do the least possible work (in particular not reallocating
// the object unless necessary).
//
Oop LargeInteger::Normalize( LargeIntegerOte* oteLi )
{
	LargeInteger* li = oteLi->m_location;

	auto size = oteLi->WordSize();
	auto last = size - 1;
	auto highPart = static_cast<int32_t>( li->m_digits[ last ] );
	if( last ) // If more than one digit, attempt to remove any which are redundant
	{
		auto liSign = SignBitOf( highPart );

		// See if high part is redundant, and remove leading sign words
		while( last > 0 && highPart == liSign ) {
			last--;
			highPart = static_cast<int32_t>( li->m_digits[ last ] );
		}

		if( last == size - 1 ) {
			oteLi->BeImmutable();
			return ToOop( oteLi ); // No redundant digits detected, return as is
		}

		if( SignBitOf( highPart ) != liSign ) {
			// Wouldn't still have correct sign if we dropped the preceeding sign bits, so add them back
			last++;
			if( last == size - 1 ) // Did we anage to shrink it at all?
			{
				oteLi->BeImmutable();
				return ToOop( oteLi ); // No, no reduction possible, return as is
			}

			ASSERT( last ); // Well there must be at least 2 digits
		}

		// If here it means can drop some leading digits
		if( !last ) {
			// Could be SmallInteger?
			if( IsIntegerValue( highPart ) )
				return IntegerObjectOf( highPart ); // Reduce to small integer
													// else drop through to remove redundant sign words - only 1 digit left
		}
		// else More than one digit required, so cannot possibly be SmallInteger

		ASSERT( last + 1 < size );
		ObjectMemory::Resize( reinterpret_cast<BytesOte*>( oteLi ), ( last + 1 ) * sizeof( uint32_t ) );
		// Drop through to return the shrunken object
	} else {
		// One one digit - try to reduce 32-bit LI to SmallInteger
		if( IsIntegerValue( highPart ) )
			return IntegerObjectOf( highPart ); // Reduce to SmallInteger
												// else drop through to return the object as is
	}

	oteLi->BeImmutable();
	return ToOop( oteLi ); // No reduction was possible, or we shrunk it
}

///////////////////////////////////////////////////////////////////////////////
// LeftShift - LargeInteger Left Shift
//
//	Shift LargeInteger left by the specified number of bits

LargeIntegerOte* LargeInteger::LeftShift( LargeIntegerOte* oteLi, SmallUinteger shift )
{
	// Doesn't matter if shift is zero, and indeed DivideUnsigned will sometimes
	// call with a zero shift in expectation of an intermediate result with an
	// extra high digit with value 0.

	auto bits = shift & 31;
	auto words = shift >> 5;

	LargeInteger* li = oteLi->m_location;

	// Assume there'll be a carry out of the high digit (or that it won't
	// be the same sign if we don't add a digit). Could do this
	// in a more sophisticated way and avoid the shrink
	const auto size = oteLi->WordSize();
	const auto resultSize = size + words + 1;

	LargeIntegerOte* oteResult = LargeInteger::NewWithLimbs( resultSize );
	LargeInteger* liResult = oteResult->m_location;

	int32_t carry = 0; // Initial carry is 0
	for( auto i = 0u; i < size - 1; i++ ) {
		int64_t digit = li->m_digits[ i ];
		int64_t accum = ( digit << bits ) | carry;
		liResult->m_digits[ i + words ] = LowLimb( accum );
		carry = HighSLimb( accum );
	}
	// Last (signed) digit unrolled to avoid condition in loop
	int64_t digit = static_cast<int32_t>( li->m_digits[ size - 1 ] );
	int64_t accum = ( digit << bits ) | carry;
	ASSERT( size + words == resultSize - 1 );
	liResult->m_digits[ resultSize - 2 ] = LowLimb( accum );
	liResult->m_digits[ resultSize - 1 ] = HighSLimb( accum );

	return oteResult;
}

///////////////////////////////////////////////////////////////////////////////
// RightShift - LargeInteger Right Shift
//
//	Shift LargeInteger right by the specified number of bits.
//	The algorithm is a fairly simple ripple carry of the shifted out bits down
//	from the high digit, with a displacement of any number of words. The only
//	slight complication is the need to right-shift the sign digit separately
//	in order to shift-in sign bits from the right, and special case handling for
//	shifts which are a multiple of 32 because shifting by 32 doesn't have the
//	expected result on Intel hardware
Oop LargeInteger::RightShift( LargeIntegerOte* oteLi, SmallUinteger shift )
{
	assert( shift != 0 ); // Doesn't matter if shift is zero, but why call if it is?

	auto bits = shift & 31;
	auto words = shift >> 5;

	LargeInteger* li = oteLi->m_location;

	const auto size = oteLi->WordSize();
	ASSERT( size > 0 );
	const ptrdiff_t resultSize = static_cast<ptrdiff_t>( size ) - words;
	if( resultSize <= 0 )
		// All bits lost. As this is an arithmetic (signed) shift, answer the sign "bit"
		return IntegerObjectOf( SignBitOf( static_cast<int32_t>( li->m_digits[ size - 1 ] ) ) );

	LargeIntegerOte* oteResult = LargeInteger::NewWithLimbs( resultSize );
	LargeInteger* liResult = oteResult->m_location;

	if( !bits ) {
		// Perform shifting of integral numbers of words separately
		// because not only is this faster (just a memcpy), but it
		// avoids problems with shifts of more than 31 bits on Intel
		// hardware (which are performed modulo 32, i.e. << 32 actually
		// results in << 0 and gives the wrong result - the operand and not 0).
		memcpy( liResult->m_digits, li->m_digits + words, resultSize * sizeof( uint32_t ) );
	} else {
		int carryShift = 32 - bits;
		ASSERT( carryShift >= 0 );

		// Do top shift separately because it contains sign
		auto digit = li->m_digits[ size - 1 ];
		// Perform an arithmetic shift (with sign carry-in) of the top digit
		liResult->m_digits[ resultSize - 1 ] = static_cast<int32_t>( digit ) >> bits;
		// The carry will be at most 31 bits
		uint32_t carry;
		for( ptrdiff_t i = resultSize - 2; i >= 0; i-- ) {
			carry = digit << carryShift;
			const ptrdiff_t j = i + words;
			ASSERT( j >= 0 && static_cast<size_t>( j ) < size );
			digit = li->m_digits[ j ];
			liResult->m_digits[ i ] = ( digit >> bits ) | carry;
		}
	}

	return ToOop( oteResult );
}

///////////////////////////////////////////////////////////////////////////////
// NegatePrivate - LargeInteger Negate (2's complement)
//
//	Negate the 2's complement LargeInteger argument
//	The answer will be normalized (hence the tricky fiddlings)
//	except that it will _not_ be converted to a SmallInteger (there is only a
//	single case where this occurs, for 16r40000000).
//  Note also that the answer will have a zero reference count.

static LargeIntegerOte* NegatePrivate( const LargeIntegerOte* oteLi )
{
	auto digits = oteLi->m_location->m_digits;

	const auto size = oteLi->WordSize();

	auto highDigit = static_cast<int32_t>( digits[ size - 1 ] );
	auto negatedSize = size;

	// Handle boundary conditions to avoid the need to allocate extra digits and/or
	// normalize the result. Because the range of positive/negative 2's complement
	// Integers differs by 1, we may have to "increase" or "reduce" the representation
	if( highDigit == -static_cast<int32_t>( 0x80000000 ) ) {
		// Will (probably) need extra zero digit to represent as positive value
		negatedSize++;
	}

	LargeIntegerOte* oteNegated = LargeInteger::NewWithLimbs( negatedSize );
	auto negated = oteNegated->m_location->m_digits;
	uint8_t carry = 1;

	for( size_t i = 0; i < size; i++ ) {
		// There is (theoretically) a minor pipelining advantage in use of ADD vs ADC, so pass the carry as the 2nd operand
		carry = _addcarry_u32( 0, ~digits[ i ], carry, negated + i );
	}

	return oteNegated;
}

Oop LargeInteger::Negate( const LargeIntegerOte* oteLi )
{
	if( IsInt64( oteLi ) ) {
		const int64_t value = Int64Value( oteLi );
		if( value != INT64_MIN )
			return NewSigned64( -value );
	}
	return NormalizeIntermediateResult( NegatePrivate( oteLi ) );
}

static Oop NegateIntermediateResult( Oop oopInteger )
{
	if( IsIntegerObject( oopInteger ) ) {
		SmallInteger intValue = IntegerValueOf( oopInteger );
		return Integer::NewSigned32( -intValue );
	} else {
		LargeIntegerOte* oteInteger = FromOop<LargeIntegerOte*>( oopInteger );
		Oop oopNegated = LargeInteger::Negate( oteInteger );
		ASSERT( oopNegated != oopInteger );
		LargeInteger::DeallocateIntermediateResult( oteInteger );
		return oopNegated;
	}
}

/******************************************************************************
 *
 * Addition
 *
 ******************************************************************************/

///////////////////////////////////////////////////////////////////////////////
// liAddSingle - LargeInteger Single-precision Add
//	Add a 32-bit Integer to a multi-limbed integer
//
LargeIntegerOte* LargeInteger::Add( const LargeIntegerOte* oteLi, const SmallInteger operand )
{
	ASSERT( operand != 0 );

	const uint32_t* const digits = oteLi->m_location->m_digits;
	const size_t numLimbs = oteLi->WordSize();
	ASSERT( numLimbs > 0 );

	LargeIntegerOte* const oteSum = LargeInteger::NewWithLimbs( numLimbs );
	uint32_t* sumDigits = oteSum->m_location->m_digits;

	uint8_t carry = _addcarry_u32( 0, digits[ 0 ], operand, sumDigits );
	const int32_t operandSign = operand >> 31;
	for( size_t i = 1; i < numLimbs; i++ )
		carry = _addcarry_u32( carry, digits[ i ], operandSign, sumDigits + i );

	// Calculate an extra sign-only digit to see if it is required
	auto liSign = static_cast<int32_t>( digits[ numLimbs - 1 ] ) >> 31;
	int32_t requiredSign;
	_addcarry_u32( carry, liSign, operandSign, reinterpret_cast<uint32_t*>( &requiredSign ) );

	// We may need to add a extra limb for the sign if the current top limb has the wrong sign
	auto sumSign = static_cast<int32_t>( sumDigits[ numLimbs - 1 ] ) >> 31;
	if( sumSign != requiredSign ) {
		// Add extra digit necessary to represent the sign
		sumDigits = reinterpret_cast<LargeInteger*>( ObjectMemory::Resize( reinterpret_cast<BytesOte*>( oteSum ), ( numLimbs + 1 ) << 2 ) )->m_digits;
		sumDigits[ numLimbs ] = requiredSign;
	}

	return oteSum;
}

///////////////////////////////////////////////////////////////////////////////
// liAdd - LargeInteger multi-precision Add
//
//	Add a multi-precision Integer to another multi-precision integer.

LargeIntegerOte* LargeInteger::Add( const LargeIntegerOte* oteOp1, const LargeIntegerOte* oteOp2 )
{
	size_t size1 = oteOp1->WordSize();
	size_t size2 = oteOp2->WordSize();

	const uint32_t* digits1;
	const uint32_t* digits2;

	if( size1 < size2 ) {
		// operand 2 is larger than operand 1, add op1 to op2
		std::swap( size1, size2 );
		digits1 = oteOp2->m_location->m_digits;
		digits2 = oteOp1->m_location->m_digits;
	} else {
		digits1 = oteOp1->m_location->m_digits;
		digits2 = oteOp2->m_location->m_digits;
	}

	ASSERT( size1 >= size2 );
	ASSERT( size1 > 0 );

	LargeIntegerOte* const oteSum = LargeInteger::NewWithLimbs( size1 );
	uint32_t* sumDigits = oteSum->m_location->m_digits;

	uint8_t carry = _addcarry_u32( 0, digits1[ 0 ], digits2[ 0 ], sumDigits );
	size_t i;
	// add up the least significant limbs up to the most-significant limb of the addend (the receiver is at least as large)
	for( i = 1; i < size2; i++ )
		carry = _addcarry_u32( carry, digits1[ i ], digits2[ i ], sumDigits + i );

	// Ripply carry up through remaining limbs of the longer LI
	int32_t sign2 = static_cast<int32_t>( digits2[ size2 - 1 ] ) >> 31;
	for( ; i < size1; i++ )
		carry = _addcarry_u32( carry, digits1[ i ], sign2, sumDigits + i );

	// Calculate an extra sign-only digit to see if it is required
	auto sign1 = static_cast<int32_t>( digits1[ size1 - 1 ] ) >> 31;
	int32_t requiredSign;
	_addcarry_u32( carry, sign1, sign2, reinterpret_cast<uint32_t*>( &requiredSign ) );

	// We may need to add a extra limb for the sign if the current top limb has the wrong sign
	auto sumSign = static_cast<int32_t>( sumDigits[ size1 - 1 ] ) >> 31;
	if( sumSign != requiredSign ) {
		// Add extra digit necessary to represent the sign
		sumDigits = reinterpret_cast<LargeInteger*>( ObjectMemory::Resize( reinterpret_cast<BytesOte*>( oteSum ), ( size1 + 1 ) << 2 ) )->m_digits;
		sumDigits[ size1 ] = requiredSign;
	}

	return oteSum;
}

///////////////////////////////////////////////////////////////////////////////
// liSubSingle - LargeInteger Single-precision Subtract
//	Subtract a single-precision (32-bit) Integer from a multi-precision integer
//	This is easy and fast (a ripple carry with special treatment for the sign digit)
//

LargeIntegerOte* LargeInteger::Sub( const LargeIntegerOte* oteLi, SmallInteger operand )
{
	const uint32_t* const digits = oteLi->m_location->m_digits;
	const size_t differenceSize = oteLi->WordSize();

	LargeIntegerOte* oteDifference = LargeInteger::NewWithLimbs( differenceSize );
	uint32_t* difference = oteDifference->m_location->m_digits;
	const size_t last = differenceSize - 1;

	// The initial "borrow" is the argument
	int32_t carry = operand * -1;

	for( size_t i = 0; i < last; i++ ) {
		// Must cast at least one operand to 64-bits so that 64-bit subtraction performed
		int64_t accum = static_cast<int64_t>( digits[ i ] ) + carry;
		difference[ i ] = LowLimb( accum );
		carry = HighSLimb( accum );
	}

	// Last digit unrolled because we need to use signed arithmetic here
	// May not sign extend correctly without cast
	int64_t accum = static_cast<int64_t>( static_cast<int32_t>( digits[ last ] ) ) + carry;
	difference[ last ] = LowLimb( accum );

	// Now drop through to handle the final borrow (in accum.HighPart) in common
	// code. This may involve growing the result if it cannot be represented as
	// a two's complement number in the current number of digits..
	if( accum < -static_cast<int64_t>( 0x80000000 ) || accum >= 0x80000000 ) {
		// Not at 32-bit two's complement number, so there must be a remaining borrow...

		// Add extra digit necessary to represent the sign
		difference = reinterpret_cast<LargeInteger*>( ObjectMemory::Resize( reinterpret_cast<BytesOte*>( oteDifference ), ( differenceSize + 1 ) << 2 ) )->m_digits;
		difference[ differenceSize ] = HighSLimb( accum );
	}

	// Made immutable by normalize
	return oteDifference;
}

LargeIntegerOte* LargeInteger::Sub( const LargeIntegerOte* oteLi, const LargeIntegerOte* oteOperand )
{
	const uint32_t* digits1 = oteLi->m_location->m_digits;
	const uint32_t* digits2 = oteOperand->m_location->m_digits;

	const size_t size = oteLi->WordSize();
	const size_t operandSize = oteOperand->WordSize();

	size_t differenceSize;
	if( size > operandSize )
		differenceSize = size;
	else
		differenceSize = operandSize;

	LargeIntegerOte* oteDifference = LargeInteger::NewWithLimbs( differenceSize );
	uint32_t* difference = oteDifference->m_location->m_digits;

	int32_t carry = 0;

	for( size_t i = 0; i < differenceSize; i++ ) {
		// TODO: Unroll this loop to avoid conditionals in loop
		// Compiler unable to optimize size() calls out
		int64_t a = i < size ? ( i == size - 1 ? static_cast<int64_t>( static_cast<int32_t>( digits1[ i ] ) ) : digits1[ i ] ) : 0;
		int64_t b = i < operandSize ? ( i == operandSize - 1 ? static_cast<int64_t>( static_cast<int32_t>( digits2[ i ] ) ) : digits2[ i ] ) : 0;

		int64_t accum = a - b + carry;
		difference[ i ] = LowLimb( accum );
		carry = HighSLimb( accum );
	}

	int32_t signLimb = static_cast<int32_t>( difference[ differenceSize - 1 ] );
	if( ( carry < 0 ) != ( signLimb < 0 ) ) {
		// Not at 32-bit two's complement number, so there must be a remaining borrow...

		// Add extra digit necessary to represent the sign
		difference = reinterpret_cast<LargeInteger*>( ObjectMemory::Resize( reinterpret_cast<BytesOte*>( oteDifference ), ( differenceSize + 1 ) << 2 ) )->m_digits;
		difference[ differenceSize ] = carry;
	}

	// Made immutable by normalize
	return oteDifference;
}

/******************************************************************************
 *
 * Multiplication
 *
 ******************************************************************************/

///////////////////////////////////////////////////////////////////////////////
// LargeInteger Single Precision Multiply
//
// Multiply a LargeInteger by a SmallInteger. Optimized for this most common case
//
Oop LargeInteger::Mul( const LargeIntegerOte* oteInner, SmallInteger outerDigit )
{
	ASSERT( outerDigit != 0 );

	const uint32_t* inner = oteInner->m_location->m_digits;
	size_t innerSize = oteInner->WordSize();

	// Can optimize case where multiplying by zero
	ASSERT( innerSize > 0 || inner[ 0 ] != 0 );

	const size_t productSize = innerSize + 1;
	LargeIntegerOte* oteProduct = LargeInteger::NewWithLimbs( productSize );
	uint32_t* product = oteProduct->m_location->m_digits;

	int32_t carry = 0;
	for( size_t i = 0; i < innerSize - 1; i++ ) {
		// This operations requires a 64-bit multiply because positive 32-bit int
		// might need 64-bit 2's complement bits to represent it
		int64_t innerDigit = inner[ i ];
		int64_t accum = innerDigit * outerDigit + carry;
		product[ i ] = LowLimb( accum );
		carry = HighSLimb( accum );
	}
	int64_t innerDigit = static_cast<int32_t>( inner[ innerSize - 1 ] );
	// This operation can be done with a single 32-bit imul yielding 64-bit result
	int64_t accum = innerDigit * outerDigit + carry;
	product[ innerSize - 1 ] = LowLimb( accum );
	product[ innerSize ] = HighSLimb( accum );

	return ToOop( oteProduct );
}

// Subtract a number of count limbs from the one of the same size at digits,
// dropping the final borrow
static void SubtractLimbs( uint32_t* digits, const uint32_t* operand, size_t count )
{
	uint8_t borrow = 0;
	for( size_t i = 0; i < count; i++ )
		borrow = _subborrow_u32( borrow, digits[ i ], operand[ i ], digits + i );
}

///////////////////////////////////////////////////////////////////////////////
// LargeInteger::Mul - Multiply one LargeInteger by another
//	Private - Answer the result of multiplying the receiver by the argument, anInteger
//
Oop LargeInteger::Mul( const LargeInteger* liOuter, const size_t outerSize, const LargeInteger* liInner, const size_t innerSize )
{
	// Can optimize case where multiplying by zero
	ASSERT( innerSize > 0 || liInner->m_digits[ 0 ] != 0 );

	const size_t productSize = innerSize + outerSize;
	LargeIntegerOte* oteProduct = LargeInteger::NewWithLimbs( productSize );
	uint32_t* product = oteProduct->m_location->m_digits;
	const uint32_t* outer = liOuter->m_digits;
	const uint32_t* inner = liInner->m_digits;

	// Multiply the limbs as if both operands were unsigned
	for( size_t i = 0; i < outerSize; i++ ) {
		const uint64_t outerDigit = outer[ i ];
		uint32_t carry = 0;
		for( size_t j = 0; j < innerSize; j++ ) {
			// At most (2^32-1)^2 + 2*(2^32-1), which is 2^64-1
			const uint64_t accum = outerDigit * inner[ j ] + product[ i + j ] + carry;
			product[ i + j ] = static_cast<uint32_t>( accum );
			carry = static_cast<uint32_t>( accum >> 32 );
		}
		product[ i + innerSize ] = carry;
	}

	// Read as unsigned, a negative operand of n limbs is 2^32n too large, and so
	// the product is too large by the other operand shifted left by n limbs
	if( static_cast<int32_t>( outer[ outerSize - 1 ] ) < 0 )
		SubtractLimbs( product + outerSize, inner, innerSize );
	if( static_cast<int32_t>( inner[ innerSize - 1 ] ) < 0 )
		SubtractLimbs( product + innerSize, outer, outerSize );

	return ToOop( oteProduct );
}

///////////////////////////////////////////////////////////////////////////////
// LargeInteger Division
//

///////////////////////////////////////////////////////////////////////////////
// liDivSingle - LargeInteger Single Precision Divide
//
//	Optimized algorithm for dividing a LargeInteger by a single-precision (i.e
//	32-bit) Integer.
//	Answer the quotient and remainder resulting from dividing the first LargeInteger argument
//	by the seond single precision integer argument

static liDiv_t DivideSingleUnsigned( const LargeIntegerOte* oteLi, SmallUinteger v )
{
	// v could be 1 greater than MaxSmallInteger as may be negated MinSmallInteger
	_ASSERTE( v <= 0x40000000 );

	const size_t qSize = oteLi->WordSize();
	uint32_t* u = oteLi->m_location->m_digits;

	LargeIntegerOte* oteQ = LargeInteger::NewWithLimbs( qSize );
	uint32_t* q = oteQ->m_location->m_digits;

	uint32_t rem = 0;
	for( ptrdiff_t i = static_cast<ptrdiff_t>( qSize ) - 1; i >= 0; i-- ) {
		uint64_t ui = u[ i ] + ( static_cast<uint64_t>( rem ) << 32 );

		// 64-bit division is done using a rather slow CRT function, but
		// this is still much faster than doing it byte-by-byte because IDIV is
		// a very slow instruction anyway.
		// The CRT divide function does at least now also calculate the remainder
		q[ i ] = static_cast<uint32_t>( ui / v );
		rem = static_cast<uint32_t>( ui % v );
	}

	liDiv_t quoAndRem;
	quoAndRem.quo = ToOop( oteQ );
	_ASSERTE( IsIntegerValue( rem ) );
	quoAndRem.rem = IntegerObjectOf( rem );

	return quoAndRem;
}

liDiv_t LargeInteger::Divide( const LargeIntegerOte* oteU, SmallInteger v )
{
	// Remainder will be SmallInteger, quotient is (potentially) unnormalized LI

	// Division by -1 can result in overflow, so just pass off to negate
	if( v == -1 ) {
		Oop oopQuo = LargeInteger::Negate( oteU );
		ASSERT( oopQuo != ToOop( oteU ) );
		return { oopQuo, ZeroPointer };
	}

	LargeInteger* liU = oteU->m_location;
	const size_t qSize = oteU->WordSize();

	// The primitives divide numbers of one or two limbs themselves, except by
	// zero, which then raises the processor's exception here
	if( qSize == 1 ) {
		// 32-bit / 32-bit, optimized case
		int32_t ui = liU->m_digits[ 0 ];
		// VS2017 compiler recognises divide and mod sequence as needing only a single idiv
		SmallInteger quot = ui / v;
		SmallInteger rem = ui % v;
		Oop oopQuo = LargeInteger::NewSigned32( quot );
		_ASSERTE( IsIntegerValue( rem ) );
		return { oopQuo, IntegerObjectOf( rem ) };
	} else if( qSize == 2 ) {
		// 64-bit / 32-bit optimized case
		int64_t ui = *reinterpret_cast<int64_t*>( liU->m_digits );
		int64_t quo = ui / v;
		int32_t rem = static_cast<int32_t>( ui % v );
		_ASSERTE( IsIntegerValue( rem ) );
		Oop oopRem = IntegerObjectOf( rem );
		return { LargeInteger::NewSigned64( quo ), oopRem };
	} else {
		// General case - numerator > 64-bits

		// I've given up on my feeble attempts to implement signed 2's complement
		// division, even by a single precision divisor, and in any case division by
		// a positive divisor is much more common and will run faster this way

		int32_t uHigh = liU->SignDigit( oteU );

		// Note: Remainder will always have same sign as numerator

		if( uHigh < 0 ) {
			// Numerator is negative

			LargeIntegerOte* absU = NegatePrivate( oteU );
			ASSERT( !absU->IsFree() );
			ASSERT( absU->m_count == 0 );

			liDiv_t quoAndRem;

			if( v < 0 ) {
				// numerator -ve, denominator -ve, quo +ve, rem -ve
				quoAndRem = DivideSingleUnsigned( absU, -v );

				// Quo OK, but must overwrite remainder with itself negated.
				// Remainder must always be SmallInteger because maximum remainder
				// is one less than absolute value of minimum SmallInteger, i.e.
				// maximum SmallInteger.
				_ASSERTE( IsIntegerObject( quoAndRem.rem ) );
				SmallInteger rem = IntegerValueOf( quoAndRem.rem );
				quoAndRem.rem = IntegerObjectOf( -rem );
			} else {
				// numerator -ve, denominator +ve, quo -ve, rem -ve

				quoAndRem = DivideSingleUnsigned( absU, v );

				quoAndRem.quo = NegateIntermediateResult( quoAndRem.quo );

				Oop oopRem = quoAndRem.rem;
				_ASSERTE( IsIntegerObject( oopRem ) );

				SmallInteger intValue = IntegerValueOf( oopRem );
				// As negative SmallInteger range is larger, negated must still be small
				intValue = -intValue;
				_ASSERTE( IsIntegerValue( intValue ) );
				quoAndRem.rem = IntegerObjectOf( intValue );
			}

			// We no longer need the absolute value of the numerator
			LargeInteger::DeallocateIntermediateResult( absU );

			return quoAndRem;
		} else {
			// Numerator is positive

			if( v < 0 ) {
				// numerator +ve, denominator -ve, quo -ve, rem +ve.
				liDiv_t quoAndRem = DivideSingleUnsigned( oteU, -v );
				quoAndRem.quo = NegateIntermediateResult( quoAndRem.quo );
				return quoAndRem;
			} else {
				// numerator +ve, denominator +ve, quo +ve, rem +ve
				return DivideSingleUnsigned( oteU, v );
			}
		}
	}

	/*		unsigned last = qSize-1;
			// Get the sign word
			int32_t ui = liU->m_digits[last];

			if (ui == 0)
			{
				// Special zero top digit used to mark positive number where top bit of preceeding
				// digit is set (would otherwise be negative)
				q->m_digits[last] = SignBitOf(v);
				rem = 0;
			}
			else
			{
				// Does not work for 32-bit numerator
				ASSERT(qSize > 1);

				ldiv_t divAndRem = divRem(v, ui);
				q->m_digits[last] = divAndRem.quot;
				rem = divAndRem.rem;
			}

			for (int i=last-1;i>=0;i--)
			{
				int64_t ui = liU->m_digits[i] + (static_cast<int64_t>(rem) << 32);
				//uint64_t ui = u->m_digits[i] + (static_cast<uint64_t>(rem) << 32);

				// 64-bit division is done using a rather slow CRT function, but
				// this is still much faster than doing it byte-by-byte because IDIV is
				// a very slow instruction anyway.
				// Its a shame the divide function doesn't also calculate the remainder!
				q->m_digits[i] = ui / v;
				rem = ui % v;
			}
		}

		liDiv_t quoAndRem;
		quoAndRem.quo = Oop(oteQ);
		// Remainder might be 32-bit, but no guarantee it will fit in a SmallInteger
		quoAndRem.rem = Integer::NewSigned32(rem);
	*/
}

static liDiv_t DivideUnsigned( LargeIntegerOte* oteEwe, LargeIntegerOte* oteVee )
{
	const uint64_t b = 0x100000000;
	const uint32_t WM1 = 0xFFFFFFFF;

	LargeInteger* liEwe = oteEwe->m_location;
	LargeInteger* liVee = oteVee->m_location;

	ptrdiff_t eweSize = oteEwe->WordSize();

	// As this is an unsigned op., we don't need leading zero
	// digit to distinguish positives
	while( liEwe->m_digits[ eweSize - 1 ] == 0 )
		eweSize--;
	ptrdiff_t veeSize = oteVee->WordSize();
	while( liVee->m_digits[ veeSize - 1 ] == 0 )
		veeSize--;

	ASSERT( veeSize > 0 );

	const ptrdiff_t n = veeSize;
	const ptrdiff_t m = eweSize - n + 1;

	if( m <= 0 ) {

		// v > u, so all remainder
		liDiv_t quoAndRem;
		quoAndRem.quo = ZeroPointer;
		quoAndRem.rem = ToOop( oteEwe );
		return quoAndRem;
	}

	// Now we follow Knuth...(except that our digits are in reverse)

	/*
		Step D1: Normalize

		Calculate a suitable power of 2, d, such that after multiplying the divisor, v,
		by d, that the high digit of v, v1, is >= b/2, where b is the base (2^32 in this
		case). i.e. shift so that the MSb of the divisor is always set
	*/
	uint32_t d = 32 - HighBit( liVee->m_digits[ n - 1 ] );
	ASSERT( d < 32 ); // Leading zeros skipped, so must be at least one bit set in the divisor

	// Note that this shift will introduce exactly one extra digit, regardless of whether
	// the d is 0, because this is a post-condition of LeftShift().
	LargeIntegerOte* oteU = LargeInteger::LeftShift( oteEwe, d );
	LargeInteger* liU = oteU->m_location;
	ASSERT( oteU->WordSize() == oteEwe->WordSize() + 1 );

	LargeIntegerOte* oteV = LargeInteger::LeftShift( oteVee, d );
	LargeInteger* liV = oteV->m_location;
	ASSERT( oteV->WordSize() == oteVee->WordSize() + 1 );

	// Allow one extra digit for sign as otherwise might get negative result
	// (could do more intelligently or at end?)
	LargeIntegerOte* oteQuo = LargeInteger::NewWithLimbs( m + 1 );
	LargeInteger* liQuo = oteQuo->m_location;

	auto v1 = liV->m_digits[ n - 1 ];
	// MUST have top bit set from normalization
	ASSERT( v1 >= 0x80000000 );

	// This version should work for single-precision divisor too
	uint32_t v2 = n > 1 ? liV->m_digits[ n - 2 ] : 0;

	for( ptrdiff_t k = 1; k <= m; k++ ) {
		const ptrdiff_t j = eweSize + 1 - k;
		// Since m = uSize-n+1, and uSize and n are at least 1, j should be at least 1
		ASSERT( j >= 1 && j <= eweSize );

		/*
			Step D3: Calculate q^
		*/
		auto uj = liU->m_digits[ j ];
		auto uj1 = liU->m_digits[ j - 1 ]; // j must be >= 1
		auto ujb = static_cast<uint64_t>( uj ) * b;

		uint32_t qHat;
		if( uj == v1 )
			qHat = WM1;
		else {
			// Because of the leading zero digit after the shift (even if zero bit positions)
			// the absolute maximum value of the ujb+uj1 is 0x7FFFFFFFFFFFFFFF, which can only occur
			// where the v1 is minimum (i.e. 0x80000000), and two consecutive words of u are
			// maximum (i.e. 16rFFFFFFFF). THEREFORE the maximum value of qHat which can result
			// from the calculation is indeed WM1
			ASSERT( ( ( ujb + static_cast<uint64_t>( uj1 ) ) / static_cast<uint64_t>( v1 ) ) <= WM1 );
			// Should be possible to divide 64-bit value by 32-bits very efficiently
			qHat = static_cast<uint32_t>( ( ujb + uj1 ) / v1 );
		}

		// Now correct any trial value of q^ which is too large
		uint32_t uj2 = j < 2 ? 0 : liU->m_digits[ j - 2 ];

		uint64_t rHat = ujb + uj1 - ( static_cast<uint64_t>( v1 ) * static_cast<uint64_t>( qHat ) );
		if( HighULimb( rHat ) == 0 ) {
			ASSERT( rHat <= WM1 );

			// Avoid compilers buggy shift behaviour, and slow multiply behavior (even for powers of 2) where
			// 64-bit numbers are concerned
			ULARGE_INTEGER rHatb;
			rHatb.LowPart = 0;

			// r^ = ujb + uj1 - v1.q^
			rHatb.HighPart = static_cast<uint32_t>( rHat );

			while( ( static_cast<uint64_t>( v2 ) * qHat > ( rHatb.QuadPart + uj2 ) ) ) {
				qHat--;
				if( rHatb.HighPart + v1 < rHatb.HighPart ) {
					// overflowed - If rHat is >= b, then v2.q^ will be < b.r^
					break;
				} else
					rHatb.HighPart += v1;
			}
		}

		/*
			Step D4: Multiply and subtract

			Replace (uj,uj1, ...,ujn) with (uj,uj1...ujn) - ((v1,v2...vn)*q^)
		*/

		// Our digits are in reverse order to Knuth
		ptrdiff_t l = j - n;

		LARGE_INTEGER carry;
		carry.QuadPart = 0;

		// For each digit, including the extra one introduced by the shift...
		for( ptrdiff_t i = 0; i <= n; i++ ) {
			ASSERT( l >= 0 && l < static_cast<ptrdiff_t>( oteU->WordSize() ) );
			auto uij = liU->m_digits[ l ];
			auto vi = liV->m_digits[ i ];

			// The product of the divisor digit and the trial quotient digit q^ (both unsigned 32-bit)
			const uint64_t qvi = static_cast<uint64_t>( vi ) * qHat;

			// accum = carry + uij - qvi needs 96 bits, because the carry is signed and can't simply be added to the
			// unsigned 64-bit product. So it's done in two halves: the low 32 bits become the digit, and the high part,
			// with the borrow or carry out of the low half (arithmetic shift), becomes the new carry.
			const int64_t low = static_cast<int64_t>( carry.LowPart ) + uij - static_cast<uint32_t>( qvi );
			const uint32_t accum = static_cast<uint32_t>( low );
			carry.QuadPart = static_cast<int64_t>( carry.HighPart ) - static_cast<int64_t>( qvi >> 32 ) + ( low >> 32 );

			liU->m_digits[ l ] = accum;
			// Minimum value of accumumlator is:
			//	-16rFFFFFFFF + 0 - (16rFFFFFFF*16rFFFFFFF) = -16rFFFFFFFF00000000
			// which requires 96 bits to represent as a 2's complement number
			// (i.e. 16rFFFFFFFF00000000100000000), but only so that the sign is
			// correct. We have to allow for this when calculating the carry -
			// if writing this in assembler we'd perform a conditional operation
			// on overflow, but unfortunately we can't easily do that in C,
			// so we must test.
			// The range of the carry is:
			//	(1-b)...+1
			// i.e. -16rFFFFFFFF..16r1, which is not trivially representable
			// as 32-bit 2's complement!
			ASSERT( carry.QuadPart >= static_cast<int64_t>( 1 - b ) && carry.QuadPart <= 1 );
			l++;
		}

		if( carry.QuadPart < 0 ) {
			/*
				Step D6: Add back
			*/

			qHat--;
			l = j - n;
			LARGE_INTEGER accum;
			accum.HighPart = 0;
			for( ptrdiff_t i = 0; i <= n; i++ ) {
				ASSERT( l >= 0 && l < static_cast<ptrdiff_t>( oteU->WordSize() ) );
				accum.QuadPart = static_cast<uint64_t>( accum.HighPart ) + liU->m_digits[ l ] + liV->m_digits[ i ];
				liU->m_digits[ l ] = accum.LowPart;
				l++;
			}
		} else {
			// Carry must be 0 or 1 since v0 is 0
			ASSERT( carry.QuadPart < 2 );
		}

		ptrdiff_t qi = m - k;
		ASSERT( qi >= 0 && qi < m );
		liQuo->m_digits[ qi ] = qHat;
	}

	// Don't need shifted divisor any more
	LargeInteger::DeallocateIntermediateResult( oteV );

	// Reverse the normalizing shift...
	// TODO: Zero high digits above?
	Oop oopRem;
	if( d == 0 )
		oopRem = ToOop( oteU );
	else {
		oopRem = LargeInteger::RightShift( oteU, d );
		ASSERT( oopRem != ToOop( oteU ) );
		LargeInteger::DeallocateIntermediateResult( oteU );
	}

	// Should be normalized later
	// oteQuo->BeImmutable();
	liDiv_t quoAndRem;
	quoAndRem.quo = ToOop( oteQuo );
	quoAndRem.rem = oopRem;

	return quoAndRem;
}

///////////////////////////////////////////////////////////////////////////////
// Divide - LargeInteger Multi-Precision Divide
//
// Answers an 8-byte structure containing quotient and remainder (may require normalization)
// Note that truncation is toward zero, not negative infinity

liDiv_t LargeInteger::Divide( LargeIntegerOte* oteU, LargeIntegerOte* oteV )
{
	LargeInteger* liU = oteU->m_location;
	LargeInteger* liV = oteV->m_location;

	auto uHigh = liU->SignDigit( oteU );
	auto vHigh = liV->SignDigit( oteV );

	liDiv_t quoAndRem;

	// Remainder will always have same sign as numerator

	if( uHigh < 0 ) {
		// Numerator is negative

		LargeIntegerOte* absU = NegatePrivate( oteU );
		ASSERT( !absU->IsFree() );
		ASSERT( absU->m_count == 0 );

		if( vHigh < 0 ) {
			// numerator -ve, denominator -ve, quo +ve, rem -ve
			LargeIntegerOte* absV = NegatePrivate( oteV );
			quoAndRem = DivideUnsigned( absU, absV );
			LargeInteger::DeallocateIntermediateResult( absV );
		} else {
			quoAndRem = DivideUnsigned( absU, oteV );

			// numerator -ve, denominator +ve, quo -ve, rem -ve
			quoAndRem.quo = NegateIntermediateResult( quoAndRem.quo );
		}

		quoAndRem.rem = NegateIntermediateResult( quoAndRem.rem );

		// We no longer need the absolute value of the numerator, however it might already have been
		// freed above if denominator was larger and the remainder was therefore that value
		if( !absU->IsFree() )
			LargeInteger::DeallocateIntermediateResult( absU );
	} else {
		// Numerator is positive

		if( vHigh < 0 ) {
			// numerator +ve, denominator -ve, quo -ve, rem +ve.
			LargeIntegerOte* absV = NegatePrivate( oteV );
			quoAndRem = DivideUnsigned( oteU, absV );
			LargeInteger::DeallocateIntermediateResult( absV );

			quoAndRem.quo = NegateIntermediateResult( quoAndRem.quo );
		} else {
			// numerator +ve, denominator +ve, quo +ve, rem +ve
			quoAndRem = DivideUnsigned( oteU, oteV );
		}
	}

	return quoAndRem;
}

///////////////////////////////////////////////////////////////////////////////
//	Bit operations

///////////////////////////////////////////////////////////////////////////////
// LargeInteger #bitAnd:
//
//	This is really pretty easy (and fast) to do, because we are using two's complement
//	notation.
//

Oop LargeInteger::BitAnd( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB )
{
	auto aSize = oteA->WordSize();
	auto bSize = oteB->WordSize();

	const uint32_t *digitsA, *digitsB;

	// The algorithm is simpler if we know A is always the longer
	if( aSize < bSize ) {
		std::swap( aSize, bSize );
		digitsA = oteB->m_location->m_digits;
		digitsB = oteA->m_location->m_digits;
	} else {
		digitsA = oteA->m_location->m_digits;
		digitsB = oteB->m_location->m_digits;
	}
	__assume( aSize >= bSize );

	LargeIntegerOte* oteR;
	uint32_t* digitsR;
	if( static_cast<int32_t>( digitsB[ bSize - 1 ] ) < 0 ) {
		// bitAnd with shorter negative number
		// The answer must have the correct sign
		oteR = LargeInteger::NewWithLimbs( aSize );
		digitsR = oteR->m_location->m_digits;
		for( auto i = bSize; i < aSize; i++ )
			digitsR[ i ] = digitsA[ i ];
	} else {
		// bitAnd with shorter positive number
		// Easier in the sense that only the digits up to the B's length
		// need be considered, but we do need to be a bit careful to
		// ensure the result is positive

		oteR = LargeInteger::NewWithLimbs( bSize );
		digitsR = oteR->m_location->m_digits;
	}

	for( size_t i = 0u; i < bSize; i++ )
		digitsR[ i ] = digitsA[ i ] & digitsB[ i ];

	// The result MUST have the correct sign, because if both negative then
	// sign bit will be set in both, and hence in the result. OR if
	// A is positive, it didn't have it sign bit set, hence the result
	// cannot have its sign bit set. OR if B is positive then it cannot
	// have its sign bit set, and hence the result cannot either.
#ifdef _DEBUG
	{
		auto aSignBit = SignBitOf( static_cast<int32_t>( digitsA[ aSize - 1 ] ) );
		auto bSignBit = SignBitOf( static_cast<int32_t>( digitsB[ bSize - 1 ] ) );
		auto rSignBit = SignBitOf( static_cast<int32_t>( digitsR[ oteR->WordSize() - 1 ] ) );
		ASSERT( ( aSignBit & bSignBit ) == rSignBit );
	}
#endif

	// Made immutable when normalized later
	return ToOop( oteR );
}

// Optimized version for common case of multi-precision receiver and single-precision mask.
Oop LargeInteger::BitAnd( const LargeIntegerOte* oteA, SmallInteger mask )
{
	if( mask >= 0 ) {
		ASSERT( IsIntegerValue( mask ) );

		// bitAnd with positive SmallInteger
		// Only the low-limb need be considered and the result must be a positive SmallInteger

		SmallInteger result = oteA->m_location->m_digits[ 0 ] & static_cast<uint32_t>( mask );
		ASSERT( IsIntegerValue( result ) );
		return IntegerObjectOf( result );
	} else {
		// bitAnd with negative SmallInteger
		// Copy across all words except the least significant
		const size_t aSize = oteA->WordSize();
		ASSERT( aSize >= 1 );
		const uint32_t* digitsA = oteA->m_location->m_digits;

		LargeIntegerOte* oteR = LargeInteger::NewWithLimbs( aSize );
		uint32_t* digitsR = oteR->m_location->m_digits;
		digitsR[ 0 ] = digitsA[ 0 ] & static_cast<uint32_t>( mask );
		for( auto i = 1u; i < aSize; i++ )
			digitsR[ i ] = digitsA[ i ];

		// The result MUST have the correct sign, because if both negative then
		// sign bit will be set in both, and hence in the result. OR if
		// A is positive, it didn't have it sign bit set, hence the result
		// cannot have its sign bit set. OR if B is positive then it cannot
		// have its sign bit set, and hence the result cannot either.

#ifdef _DEBUG
		{
			int aSignBit = SignBitOf( static_cast<int32_t>( digitsA[ aSize - 1 ] ) );
			int bSignBit = SignBitOf( static_cast<int32_t>( mask ) );
			int rSignBit = SignBitOf( static_cast<int32_t>( digitsR[ oteR->WordSize() - 1 ] ) );
			ASSERT( ( aSignBit & bSignBit ) == rSignBit );
		}
#endif

		// Made immutable when normalized later
		return ToOop( oteR );
	}
}

///////////////////////////////////////////////////////////////////////////////
// LargeInteger #bitOr:
//
//	Again easy (and fast) to do, because we are using two's complement notation.
//
LargeIntegerOte* LargeInteger::BitOr( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB )
{
	size_t aSize = oteA->WordSize();
	size_t bSize = oteB->WordSize();

	const uint32_t *digitsA, *digitsB;

	// The algorithm is simpler if we know A is always the longer
	if( aSize < bSize ) {
		std::swap( aSize, bSize );
		digitsA = oteB->m_location->m_digits;
		digitsB = oteA->m_location->m_digits;
	} else {
		digitsA = oteA->m_location->m_digits;
		digitsB = oteB->m_location->m_digits;
	}
	__assume( aSize >= bSize );

	LargeIntegerOte* oteR = LargeInteger::NewWithLimbs( aSize );
	uint32_t* digitsR = oteR->m_location->m_digits;

	// Treatment of digits of A (always longer) above size of B
	// differs according to sign of B
	if( static_cast<int32_t>( digitsB[ bSize - 1 ] ) < 0 ) {
		// bitOr with shorter negative number
		// The answer must be negative
		// All the digits above the size of B will be -1
		// (anything bitOr'd with 2's complement -1 is -1).
		for( auto i = bSize; i < aSize; i++ )
			digitsR[ i ] = static_cast<uint32_t>( -1 );
	} else {
		// bitOr with shorter positive number
		// Just copy across the digits from A
		for( auto i = bSize; i < aSize; i++ )
			digitsR[ i ] = digitsA[ i ];
	}

	for( auto i = 0u; i < bSize; i++ )
		digitsR[ i ] = digitsA[ i ] | digitsB[ i ];

	// Debug check the result has the correct sign
#ifdef _DEBUG
	{
		int aSignBit = SignBitOf( static_cast<int32_t>( digitsA[ aSize - 1 ] ) );
		int bSignBit = SignBitOf( static_cast<int32_t>( digitsB[ bSize - 1 ] ) );
		int rSignBit = SignBitOf( static_cast<int32_t>( digitsR[ oteR->WordSize() - 1 ] ) );
		ASSERT( ( aSignBit | bSignBit ) == rSignBit );
	}
#endif

	// Made immutable when normalized late
	// oteR->BeImmutable();
	return oteR;
}

// Optimized version for common case of multi-precision receiver and single-precision mask.
LargeIntegerOte* LargeInteger::BitOr( const LargeIntegerOte* oteA, SmallInteger mask )
{
	const uint32_t* digitsA = oteA->m_location->m_digits;
	const size_t aSize = oteA->WordSize();
	ASSERT( aSize >= 1 );

	LargeIntegerOte* oteR = LargeInteger::NewWithLimbs( aSize );
	uint32_t* digitsR = oteR->m_location->m_digits;
	if( mask < 0 ) {
		// bitOr with single-precision negative number
		// All high digits must be -1 (anything bitOr'd
		// with -1 is -1).
		for( auto i = 1u; i < aSize; i++ )
			digitsR[ i ] = static_cast<uint32_t>( -1 );
	} else {
		// bitOr with single-precision positive number
		// Copy across digits other than the first from A
		for( auto i = 1u; i < aSize; i++ )
			digitsR[ i ] = digitsA[ i ];
	}

	digitsR[ 0 ] = digitsA[ 0 ] | static_cast<uint32_t>( mask );

	// Debug check the result has the correct sign
#ifdef _DEBUG
	{
		int aSignBit = SignBitOf( static_cast<int32_t>( digitsA[ aSize - 1 ] ) );
		int bSignBit = SignBitOf( static_cast<int32_t>( mask ) );
		int rSignBit = SignBitOf( static_cast<int32_t>( digitsR[ oteR->WordSize() - 1 ] ) );
		ASSERT( ( aSignBit | bSignBit ) == rSignBit );
	}
#endif

	// Made immutable when normalized late
	// oteR->BeImmutable();
	return oteR;
}

///////////////////////////////////////////////////////////////////////////////
// LargeInteger #bitXor:
//

LargeIntegerOte* LargeInteger::BitXor( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB )
{
	size_t aSize = oteA->WordSize();
	size_t bSize = oteB->WordSize();

	const uint32_t *digitsA, *digitsB;

	// The algorithm is simpler if we know A is always the longer
	if( aSize < bSize ) {
		std::swap( aSize, bSize );

		digitsA = oteB->m_location->m_digits;
		digitsB = oteA->m_location->m_digits;
	} else {
		digitsA = oteA->m_location->m_digits;
		digitsB = oteB->m_location->m_digits;
	}
	__assume( aSize >= bSize );

	LargeIntegerOte* oteR = LargeInteger::NewWithLimbs( aSize );
	uint32_t* digitsR = oteR->m_location->m_digits;

	// Treatment of digits of A (always longer) above size of B
	// differs according to sign of B
	if( static_cast<int32_t>( digitsB[ bSize - 1 ] ) < 0 ) {
		// bitXor with shorter negative number
		for( auto i = bSize; i < aSize; i++ )
			digitsR[ i ] = digitsA[ i ] ^ static_cast<uint32_t>( -1 );
	} else {
		// bitXor with shorter positive number
		// Just copy across the digits from A
		for( auto i = bSize; i < aSize; i++ )
			digitsR[ i ] = digitsA[ i ];
	}

	for( auto i = 0u; i < bSize; i++ )
		digitsR[ i ] = digitsA[ i ] ^ digitsB[ i ];

	// Debug check the result has the correct sign
#ifdef _DEBUG
	{
		int aSignBit = SignBitOf( static_cast<int32_t>( digitsA[ aSize - 1 ] ) );
		int bSignBit = SignBitOf( static_cast<int32_t>( digitsB[ bSize - 1 ] ) );
		int rSignBit = SignBitOf( static_cast<int32_t>( digitsR[ oteR->WordSize() - 1 ] ) );
		ASSERT( ( aSignBit ^ bSignBit ) == rSignBit );
	}
#endif

	// Made immutable when normalized later
	return oteR;
}

// Optimized version for common case of multi-precision receiver and single-precision mask.
LargeIntegerOte* LargeInteger::BitXor( const LargeIntegerOte* oteA, SmallInteger mask )
{
	const uint32_t* digitsA = oteA->m_location->m_digits;
	const size_t aSize = oteA->WordSize();
	ASSERT( aSize >= 1 );

	LargeIntegerOte* oteR = LargeInteger::NewWithLimbs( aSize );
	uint32_t* digitsR = oteR->m_location->m_digits;
	if( mask < 0 ) {
		// bitXor with single-precision negative number
		for( auto i = 1u; i < aSize; i++ )
			digitsR[ i ] = digitsA[ i ] ^ static_cast<uint32_t>( -1 );
	} else {
		// bitXor with single-precision positive number
		// Copy across digits other than the first from A
		for( auto i = 1u; i < aSize; i++ )
			digitsR[ i ] = digitsA[ i ];
	}

	digitsR[ 0 ] = digitsA[ 0 ] ^ static_cast<uint32_t>( mask );

	// Debug check the result has the correct sign
#ifdef _DEBUG
	{
		int aSignBit = SignBitOf( static_cast<int32_t>( digitsA[ aSize - 1 ] ) );
		int bSignBit = SignBitOf( static_cast<int32_t>( mask ) );
		int rSignBit = SignBitOf( static_cast<int32_t>( digitsR[ oteR->WordSize() - 1 ] ) );
		ASSERT( ( aSignBit ^ bSignBit ) == rSignBit );
	}
#endif

	// Made immutable when normalized later
	return oteR;
}
