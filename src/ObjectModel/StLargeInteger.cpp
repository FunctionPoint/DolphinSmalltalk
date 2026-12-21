/******************************************************************************

	File: StLargeInteger.cpp

	Description:

	The implementation of class LargeInteger (StLargeInteger.h).

	These differ from standard ST-80 in that Dolphin represents LargeIntegers
	in two's complement representation with a 4-byte (uint32_t) granularity, i.e
	LargeIntegers are 8, 12, 16, etc bytes long.

	The use of x4 two's complement has certain implications:
	- External interfacing is easier, since the representation of Integers up
	to 64-bits long is the same as that expected by Win32 (i.e. a LARGE_INTEGER
	looks the same as the same valued LargeInteger).
	- Only a single class, LargeInteger, is required.
	- Certain ops. can be performed more quickly using 64-bit arithmetic with
	32-bit operands.
	- 8-byte 2's complement LargeIntegers cannot represent the same range of
	Integers as 8-byte sign-magnitude LargeIntegers, so some Integer values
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

#include <algorithm>
#include <functional>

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

namespace {
// The 32-bit digits of an operand, the lowest first, in two's complement: those
// of a LargeInteger, or of a SmallInteger, which has one or two
class IntegerDigits
{
public:
	explicit IntegerDigits( const LargeIntegerOte* oteLi ) :
		m_digits( oteLi->m_location->m_digits ),
		m_count( LargeInteger::DigitCount( oteLi ) )
	{
	}

	explicit IntegerDigits( int64_t value ) :
		m_own{ static_cast<uint32_t>( value ), static_cast<uint32_t>( value >> 32 ) },
		m_digits( m_own ),
		m_count( value == static_cast<int32_t>( value ) ? 1 : 2 )
	{
	}

	IntegerDigits( const IntegerDigits& ) = delete;
	IntegerDigits& operator=( const IntegerDigits& ) = delete;

	uint32_t operator[]( size_t i ) const
	{
		return m_digits[ i ];
	}

	const uint32_t* Begin() const
	{
		return m_digits;
	}

	size_t Count() const
	{
		return m_count;
	}

	// What all the digits above the highest one would be
	uint32_t SignDigit() const
	{
		return static_cast<uint32_t>( SignBitOf( static_cast<int32_t>( m_digits[ m_count - 1 ] ) ) );
	}

private:
	uint32_t m_own[ 2 ] = {};
	const uint32_t* m_digits;
	size_t m_count;
};
} // namespace

LargeIntegerOte* LargeInteger::NewWithLimbs( size_t limbs )
{
	return reinterpret_cast<LargeIntegerOte*>( ObjectMemory::NewByteObject<false, true>( Pointers.ClassLargeInteger, limbs * sizeof( uint32_t ) ) );
}

size_t LargeInteger::DigitCount( const LargeIntegerOte* oteLi )
{
	return oteLi->Size() / sizeof( uint32_t );
}

bool LargeInteger::IsInt64( const LargeIntegerOte* oteLi )
{
	return LargeInteger::DigitCount( oteLi ) <= 2;
}

int64_t LargeInteger::Int64Value( const LargeIntegerOte* oteLi )
{
	assert( IsInt64( oteLi ) );
	const uint32_t* digits = oteLi->m_location->m_digits;
	return LargeInteger::DigitCount( oteLi ) == 2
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
	return static_cast<int32_t>( m_digits[ LargeInteger::DigitCount( oteLi ) - 1 ] );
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

// The answer isn't normalized: it is a LargeInteger even if the value fits in a
// SmallInteger.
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
// This is achieved by removing all leading digits that only repeat the sign, and
// answering a SmallInteger if the value is in range. The object is only
// reallocated if necessary.
//
Oop LargeInteger::Normalize( LargeIntegerOte* oteLi )
{
	const uint32_t* const digits = oteLi->m_location->m_digits;
	const size_t size = LargeInteger::DigitCount( oteLi );

	size_t needed = size;
	while( needed > 1 && static_cast<int32_t>( digits[ needed - 1 ] ) == SignBitOf( static_cast<int32_t>( digits[ needed - 2 ] ) ) )
		needed--;

	if( needed <= 2 ) {
		const int64_t value = needed == 2
								  ? *reinterpret_cast<const int64_t*>( digits )
								  : static_cast<int32_t>( digits[ 0 ] );
		if( IsIntegerValue( value ) )
			return IntegerObjectOf( value );
	}

	if( needed < size )
		ObjectMemory::Resize( reinterpret_cast<BytesOte*>( oteLi ), needed * sizeof( uint32_t ) );

	oteLi->BeImmutable();
	return ToOop( oteLi );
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

	const uint32_t bits = shift & 31;
	auto words = shift >> 5;

	LargeInteger* li = oteLi->m_location;

	// Assume there'll be a carry out of the high digit (or that it won't
	// be the same sign if we don't add a digit). Could do this
	// in a more sophisticated way and avoid the shrink
	const auto size = LargeInteger::DigitCount( oteLi );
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

	const uint32_t bits = shift & 31;
	auto words = shift >> 5;

	LargeInteger* li = oteLi->m_location;

	const auto size = LargeInteger::DigitCount( oteLi );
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
		const uint32_t carryShift = 32 - bits;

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
//	single case where this occurs, for SmallInteger maximum + 1).
//  Note also that the answer will have a zero reference count.

static LargeIntegerOte* NegatePrivate( const LargeIntegerOte* oteLi )
{
	auto digits = oteLi->m_location->m_digits;

	const auto size = LargeInteger::DigitCount( oteLi );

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
		return Integer::NewSigned64( -static_cast<int64_t>( IntegerValueOf( oopInteger ) ) );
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
 * Addition and subtraction
 *
 ******************************************************************************/

// Append the digit that holds the sign, if the highest digit of a sum or
// difference has the wrong sign
static LargeIntegerOte* ExtendSign( LargeIntegerOte* ote, uint32_t signDigit )
{
	const size_t size = LargeInteger::DigitCount( ote );
	if( SignBitOf( static_cast<int32_t>( ote->m_location->m_digits[ size - 1 ] ) ) != static_cast<int32_t>( signDigit ) ) {
		ObjectMemory::Resize( reinterpret_cast<BytesOte*>( ote ), ( size + 1 ) * sizeof( uint32_t ) );
		ote->m_location->m_digits[ size ] = signDigit;
	}
	return ote;
}

// Apply an operation to each pair of digits, with a carry (or borrow) from one
// to the next. An operand with fewer digits is extended with its sign. The
// result isn't normalized.
template <auto OpWithCarry>
static LargeIntegerOte* CombineWithCarry( const IntegerDigits& a, const IntegerDigits& b )
{
	const size_t sizeA = a.Count();
	const size_t sizeB = b.Count();
	LargeIntegerOte* const oteResult = LargeInteger::NewWithLimbs( std::max<size_t>( sizeA, sizeB ) );
	uint32_t* const result = oteResult->m_location->m_digits;
	const uint32_t signA = a.SignDigit();
	const uint32_t signB = b.SignDigit();

	uint8_t carry = 0;
	size_t i = 0;
	for( const size_t common = std::min<size_t>( sizeA, sizeB ); i < common; i++ )
		carry = OpWithCarry( carry, a[ i ], b[ i ], result + i );
	// Only one of these loops runs, for the digits that the longer operand has more
	for( ; i < sizeA; i++ )
		carry = OpWithCarry( carry, a[ i ], signB, result + i );
	for( ; i < sizeB; i++ )
		carry = OpWithCarry( carry, signA, b[ i ], result + i );

	// One more digit, to see what the sign must be
	uint32_t signDigit;
	OpWithCarry( carry, signA, signB, &signDigit );
	return ExtendSign( oteResult, signDigit );
}

static __forceinline uint8_t AddDigits( uint8_t carry, uint32_t a, uint32_t b, uint32_t* sum )
{
	return _addcarry_u32( carry, a, b, sum );
}

static __forceinline uint8_t SubtractDigits( uint8_t borrow, uint32_t a, uint32_t b, uint32_t* difference )
{
	return _subborrow_u32( borrow, a, b, difference );
}

LargeIntegerOte* LargeInteger::Add( const LargeIntegerOte* oteLi, SmallInteger operand )
{
	return CombineWithCarry<AddDigits>( IntegerDigits( oteLi ), IntegerDigits( operand ) );
}

LargeIntegerOte* LargeInteger::Add( const LargeIntegerOte* oteOp1, const LargeIntegerOte* oteOp2 )
{
	return CombineWithCarry<AddDigits>( IntegerDigits( oteOp1 ), IntegerDigits( oteOp2 ) );
}

LargeIntegerOte* LargeInteger::Sub( const LargeIntegerOte* oteLi, SmallInteger operand )
{
	return CombineWithCarry<SubtractDigits>( IntegerDigits( oteLi ), IntegerDigits( operand ) );
}

LargeIntegerOte* LargeInteger::Sub( const LargeIntegerOte* oteLi, const LargeIntegerOte* oteOperand )
{
	return CombineWithCarry<SubtractDigits>( IntegerDigits( oteLi ), IntegerDigits( oteOperand ) );
}

/******************************************************************************
 *
 * Multiplication
 *
 ******************************************************************************/

// Subtract a number of count limbs from the one of the same size at digits,
// dropping the final borrow
static void SubtractLimbs( uint32_t* digits, const uint32_t* operand, size_t count )
{
	uint8_t borrow = 0;
	for( size_t i = 0; i < count; i++ )
		borrow = _subborrow_u32( borrow, digits[ i ], operand[ i ], digits + i );
}

// Multiply two integers of any size. The result isn't normalized. It is faster
// if the outer operand is the shorter one.
static Oop MultiplyDigits( const IntegerDigits& outer, const IntegerDigits& inner )
{
	const size_t outerSize = outer.Count();
	const size_t innerSize = inner.Count();
	LargeIntegerOte* oteProduct = LargeInteger::NewWithLimbs( innerSize + outerSize );
	uint32_t* product = oteProduct->m_location->m_digits;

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
		SubtractLimbs( product + outerSize, inner.Begin(), innerSize );
	if( static_cast<int32_t>( inner[ innerSize - 1 ] ) < 0 )
		SubtractLimbs( product + innerSize, outer.Begin(), outerSize );

	return ToOop( oteProduct );
}

// Multiply by an integer of 32 bits, which is the most common case and faster
static Oop MultiplyByDigit( const LargeIntegerOte* oteInner, int32_t outerDigit )
{
	const uint32_t* inner = oteInner->m_location->m_digits;
	const size_t innerSize = LargeInteger::DigitCount( oteInner );
	LargeIntegerOte* oteProduct = LargeInteger::NewWithLimbs( innerSize + 1 );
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

Oop LargeInteger::Mul( const LargeIntegerOte* oteInner, SmallInteger outer )
{
	return outer == static_cast<int32_t>( outer )
			   ? MultiplyByDigit( oteInner, static_cast<int32_t>( outer ) )
			   : MultiplyDigits( IntegerDigits( outer ), IntegerDigits( oteInner ) );
}

Oop LargeInteger::Mul( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB )
{
	const bool isAShorter = LargeInteger::DigitCount( oteA ) <= LargeInteger::DigitCount( oteB );
	return MultiplyDigits( IntegerDigits( isAShorter ? oteA : oteB ), IntegerDigits( isAShorter ? oteB : oteA ) );
}

Oop LargeInteger::Mul( int64_t a, int64_t b )
{
	return MultiplyDigits( IntegerDigits( a ), IntegerDigits( b ) );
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

static liDiv_t DivideSingleUnsigned( const LargeIntegerOte* oteLi, uint32_t v )
{
	const size_t qSize = LargeInteger::DigitCount( oteLi );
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

liDiv_t LargeInteger::Divide( LargeIntegerOte* oteU, SmallInteger divisor )
{
	// The quotient is (potentially) an unnormalized LargeInteger

	// Division by -1 can result in overflow, so just pass off to negate
	if( divisor == -1 ) {
		Oop oopQuo = LargeInteger::Negate( oteU );
		ASSERT( oopQuo != ToOop( oteU ) );
		return { oopQuo, ZeroPointer };
	}

	const int64_t v = divisor;

	// The primitives divide numbers of one or two limbs themselves, except by
	// zero, which then raises the processor's exception here
	if( IsInt64( oteU ) ) {
		const int64_t u = Int64Value( oteU );
		return { NewSigned64( u / v ), NewSigned64( u % v ) };
	}

	const uint64_t absV = v < 0 ? 0 - static_cast<uint64_t>( v ) : static_cast<uint64_t>( v );
	if( absV > UINT32_MAX ) {
		LargeIntegerOte* oteV = NewFromInt64( v );
		const liDiv_t quoAndRem = Divide( oteU, oteV );
		DeallocateIntermediateResult( oteV );
		return quoAndRem;
	}

	// Divide the absolute values. The quotient is negative if the signs differ,
	// and the remainder has the sign of the numerator. It is less than the
	// divisor, so always a SmallInteger.
	const uint32_t digitV = static_cast<uint32_t>( absV );
	const bool isNegativeU = oteU->m_location->SignDigit( oteU ) < 0;

	liDiv_t quoAndRem;
	if( isNegativeU ) {
		LargeIntegerOte* absU = NegatePrivate( oteU );
		quoAndRem = DivideSingleUnsigned( absU, digitV );
		DeallocateIntermediateResult( absU );
		_ASSERTE( IsIntegerObject( quoAndRem.rem ) );
		quoAndRem.rem = IntegerObjectOf( -IntegerValueOf( quoAndRem.rem ) );
	} else
		quoAndRem = DivideSingleUnsigned( oteU, digitV );

	if( isNegativeU != ( v < 0 ) )
		quoAndRem.quo = NegateIntermediateResult( quoAndRem.quo );
	return quoAndRem;
}

static liDiv_t DivideUnsigned( LargeIntegerOte* oteEwe, LargeIntegerOte* oteVee )
{
	const uint64_t b = 0x100000000;
	const uint32_t WM1 = 0xFFFFFFFF;

	LargeInteger* liEwe = oteEwe->m_location;
	LargeInteger* liVee = oteVee->m_location;

	ptrdiff_t eweSize = LargeInteger::DigitCount( oteEwe );

	// As this is an unsigned op., we don't need leading zero
	// digit to distinguish positives
	while( liEwe->m_digits[ eweSize - 1 ] == 0 )
		eweSize--;
	ptrdiff_t veeSize = LargeInteger::DigitCount( oteVee );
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
	ASSERT( LargeInteger::DigitCount( oteU ) == LargeInteger::DigitCount( oteEwe ) + 1 );

	LargeIntegerOte* oteV = LargeInteger::LeftShift( oteVee, d );
	LargeInteger* liV = oteV->m_location;
	ASSERT( LargeInteger::DigitCount( oteV ) == LargeInteger::DigitCount( oteVee ) + 1 );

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
			ASSERT( l >= 0 && l < static_cast<ptrdiff_t>( LargeInteger::DigitCount( oteU ) ) );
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
				ASSERT( l >= 0 && l < static_cast<ptrdiff_t>( LargeInteger::DigitCount( oteU ) ) );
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
// Answers the quotient and remainder (may require normalization)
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
//
//	These are easy (and fast), because we are using two's complement notation.

// Apply an operation to each pair of the lowest digits, size in all, extending
// an operand that has fewer digits with its sign. Made immutable when the
// result is normalized.
template <class Op>
static LargeIntegerOte* CombineBits( const IntegerDigits& a, const IntegerDigits& b, size_t size, Op op )
{
	LargeIntegerOte* const oteResult = LargeInteger::NewWithLimbs( size );
	uint32_t* const result = oteResult->m_location->m_digits;
	const size_t sizeA = std::min<size_t>( a.Count(), size );
	const size_t sizeB = std::min<size_t>( b.Count(), size );

	size_t i = 0;
	for( const size_t common = std::min<size_t>( sizeA, sizeB ); i < common; i++ )
		result[ i ] = op( a[ i ], b[ i ] );
	// Only one of these loops runs, for the digits that the longer operand has more
	for( const uint32_t signB = b.SignDigit(); i < sizeA; i++ )
		result[ i ] = op( a[ i ], signB );
	for( const uint32_t signA = a.SignDigit(); i < sizeB; i++ )
		result[ i ] = op( signA, b[ i ] );

	// The sign needs no more digits
	ASSERT( static_cast<uint32_t>( SignBitOf( static_cast<int32_t>( result[ size - 1 ] ) ) ) == op( a.SignDigit(), b.SignDigit() ) );
	return oteResult;
}

static Oop AndDigits( const IntegerDigits& a, const IntegerDigits& b )
{
	// Above the digits of a positive operand the result is all zeros
	size_t size = std::max<size_t>( a.Count(), b.Count() );
	if( a.SignDigit() == 0 )
		size = std::min<size_t>( size, a.Count() );
	if( b.SignDigit() == 0 )
		size = std::min<size_t>( size, b.Count() );
	return ToOop( CombineBits( a, b, size, std::bit_and<uint32_t>{} ) );
}

Oop LargeInteger::BitAnd( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB )
{
	return AndDigits( IntegerDigits( oteA ), IntegerDigits( oteB ) );
}

Oop LargeInteger::BitAnd( const LargeIntegerOte* oteA, SmallInteger mask )
{
	if( mask >= 0 ) {
		// The result is a positive SmallInteger, whatever the higher digits are
		const uint32_t* digits = oteA->m_location->m_digits;
		const int64_t low = IsInt64( oteA ) ? Int64Value( oteA ) : *reinterpret_cast<const int64_t*>( digits );
		return IntegerObjectOf( low & mask );
	}
	return AndDigits( IntegerDigits( oteA ), IntegerDigits( mask ) );
}

static LargeIntegerOte* OrDigits( const IntegerDigits& a, const IntegerDigits& b )
{
	return CombineBits( a, b, std::max<size_t>( a.Count(), b.Count() ), std::bit_or<uint32_t>{} );
}

LargeIntegerOte* LargeInteger::BitOr( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB )
{
	return OrDigits( IntegerDigits( oteA ), IntegerDigits( oteB ) );
}

LargeIntegerOte* LargeInteger::BitOr( const LargeIntegerOte* oteA, SmallInteger mask )
{
	return OrDigits( IntegerDigits( oteA ), IntegerDigits( mask ) );
}

static LargeIntegerOte* XorDigits( const IntegerDigits& a, const IntegerDigits& b )
{
	return CombineBits( a, b, std::max<size_t>( a.Count(), b.Count() ), std::bit_xor<uint32_t>{} );
}

LargeIntegerOte* LargeInteger::BitXor( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB )
{
	return XorDigits( IntegerDigits( oteA ), IntegerDigits( oteB ) );
}

LargeIntegerOte* LargeInteger::BitXor( const LargeIntegerOte* oteA, SmallInteger mask )
{
	return XorDigits( IntegerDigits( oteA ), IntegerDigits( mask ) );
}
