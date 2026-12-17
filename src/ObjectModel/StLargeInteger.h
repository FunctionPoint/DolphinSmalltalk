#pragma once

/******************************************************************************

	File: StLargeInteger.h

	Description:

	VM representation of Smalltalk class LargeInteger.

	N.B. The class here defined is well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StInteger.h"

// Return structure for results of LargeInteger division subroutines
struct liDiv_t {
	Oop quo;
	Oop rem;
};

namespace St {
// Large integer is a variable byte subclass of Integer (it contains
// a byte array which represents the value of the integer)
class LargeInteger : public Integer
{
public:
	uint32_t m_digits[]; // Variable length array of 32-bit digits

	static LargeIntegerOte* NewWithLimbs( size_t limbs );

	// Does the integer have at most 64 bits, as every address has? The
	// primitives then use the processor's 64-bit arithmetic on its value.
	static bool IsInt64( const LargeIntegerOte* oteLi );
	static int64_t Int64Value( const LargeIntegerOte* oteLi );

	// Answer a signed 32 or 64-bit LargeInteger from the unsigned 32-bit argument
	static LargeIntegerOte* NewFromUint32( uint32_t value );
	// Answer a 32-bit LargeInteger from the signed 32-bit argument
	static LargeIntegerOte* NewFromInt32( int32_t value );
	// Answer a 64-bit LargeInteger from the signed 64-bit argument
	static LargeIntegerOte* NewFromInt64( int64_t value );

	static Oop Normalize( LargeIntegerOte* oteLi );
	// Free an intermediate result, unless it is a SmallInteger
	static void DeallocateIntermediateResult( LargeIntegerOte* liOte );
	static void DeallocateIntermediateResult( Oop oopResult );
	// Normalize an intermediate result, which may be a SmallInteger, freeing a
	// LargeInteger that is no longer needed
	static Oop NormalizeIntermediateResult( LargeIntegerOte* oteLi );
	static Oop NormalizeIntermediateResult( Oop integerPointer );

	static Oop Negate( const LargeIntegerOte* oteLi );

	static LargeIntegerOte* Add( const LargeIntegerOte* oteOp1, SmallInteger op2 );
	static LargeIntegerOte* Add( const LargeIntegerOte* oteOp1, const LargeIntegerOte* oteOp2 );

	static LargeIntegerOte* Sub( const LargeIntegerOte* oteLi, SmallInteger operand );
	static LargeIntegerOte* Sub( const LargeIntegerOte* oteLi, const LargeIntegerOte* oteOperand );

	static liDiv_t Divide( const LargeIntegerOte* oteOp1, SmallInteger op2 );
	static liDiv_t Divide( LargeIntegerOte* oteU, LargeIntegerOte* oteV );

	static Oop Mul( const LargeIntegerOte* oteInner, SmallInteger outerDigit );
	static Oop Mul( const LargeInteger* liOuter, const size_t outerSize, const LargeInteger* liInner, const size_t innerSize );

	static Oop BitAnd( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB );
	static Oop BitAnd( const LargeIntegerOte* oteA, SmallInteger mask );
	static LargeIntegerOte* BitOr( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB );
	static LargeIntegerOte* BitOr( const LargeIntegerOte* oteA, SmallInteger mask );
	static LargeIntegerOte* BitXor( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB );
	static LargeIntegerOte* BitXor( const LargeIntegerOte* oteA, SmallInteger mask );

	// Shift left by shift bits (the result isn't normalized), or right (the
	// result may be a SmallInteger)
	static LargeIntegerOte* LeftShift( LargeIntegerOte* oteLi, SmallUinteger shift );
	static Oop RightShift( LargeIntegerOte* oteLi, SmallUinteger shift );

	int32_t SignDigit( const LargeIntegerOte* oteLi ) const;
	int32_t Sign( const LargeIntegerOte* oteLi ) const;
	int32_t SignBit( const LargeIntegerOte* oteLi ) const;
};
} // namespace St
