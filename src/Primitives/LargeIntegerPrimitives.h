#pragma once

// LargeIntegerPrimitives.h: the LargeInteger primitives
// (LargeIntegerPrimitives.cpp). The receiver is always a LargeInteger; the
// argument may be a SmallInteger or a LargeInteger, and anything else fails.
// Results are normalized, so they are SmallIntegers where they fit.

#include "Primitive.h"
#include "OteTypes.h"

class LargeIntegerPrimitives
{
public:
	// Binary operations with a SmallInteger zero as absorbing element (the
	// result is zero: #* and #bitAnd:), or as identity (the result is the
	// receiver: #+, #-, #bitOr: and #bitXor:)
	template <auto Op, auto OpSingle, auto OpInt64>
	static Oop* AbsorbingZeroOp( Oop* const sp, primargcount_t argCount );
	template <auto Op, auto OpSingle, auto OpInt64>
	static Oop* IdentityZeroOp( Oop* const sp, primargcount_t argCount );

	// Division: #/ (exact only), #// and #\\ (rounding towards negative
	// infinity) and #quo: (truncating)
	static Oop* Divide( Oop* const sp, primargcount_t argCount );
	static Oop* Div( Oop* const sp, primargcount_t argCount );
	static Oop* Mod( Oop* const sp, primargcount_t argCount );
	static Oop* Quo( Oop* const sp, primargcount_t argCount );

	// Comparisons: #= and the relational operators, where Lt is the answer when
	// the receiver is less than the argument, and Eq when they are equal
	static Oop* Equal( Oop* const sp, primargcount_t argCount );
	template <bool Lt, bool Eq>
	static Oop* Compare( Oop* const sp, primargcount_t argCount );

	// Bit operations: #bitInvert, #bitShift: and #highBit
	static Oop* BitInvert( Oop* const sp, primargcount_t argCount );
	static Oop* BitShift( Oop* const sp, primargcount_t argCount );
	static Oop* HighBit( Oop* const sp, primargcount_t argCount );

	// Unary operations (negation and normalization, Op answering the result)
	// and #asFloat
	template <auto Op>
	static Oop* UnaryOp( Oop* const sp, primargcount_t argCount );
	static Oop* AsFloat( Oop* const sp, primargcount_t argCount );

	// The operations that the templated primitives apply, named in the
	// primitive table. The ...Single versions take a SmallInteger argument.
	// The ...Int64 versions are used first, when both operands have at most 64
	// bits, and answer whether the result does too.
	static LargeIntegerOte* Add( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB );
	static LargeIntegerOte* AddSingle( const LargeIntegerOte* oteA, SmallInteger b );
	static bool AddInt64( int64_t a, int64_t b, int64_t& result );
	static LargeIntegerOte* Sub( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB );
	static LargeIntegerOte* SubSingle( const LargeIntegerOte* oteA, SmallInteger b );
	static bool SubInt64( int64_t a, int64_t b, int64_t& result );
	static Oop Mul( const LargeIntegerOte* oteOuter, const LargeIntegerOte* oteInner );
	static Oop MulSingle( const LargeIntegerOte* oteInner, SmallInteger outerDigit );
	static bool MulInt64( int64_t a, int64_t b, int64_t& result );
	static Oop BitAnd( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB );
	static Oop BitAndSingle( const LargeIntegerOte* oteA, SmallInteger mask );
	static bool BitAndInt64( int64_t a, int64_t b, int64_t& result );
	static LargeIntegerOte* BitOr( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB );
	static LargeIntegerOte* BitOrSingle( const LargeIntegerOte* oteA, SmallInteger mask );
	static bool BitOrInt64( int64_t a, int64_t b, int64_t& result );
	static LargeIntegerOte* BitXor( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB );
	static LargeIntegerOte* BitXorSingle( const LargeIntegerOte* oteA, SmallInteger mask );
	static bool BitXorInt64( int64_t a, int64_t b, int64_t& result );
	static Oop Negate( const LargeIntegerOte* oteA );
	static Oop Normalize( LargeIntegerOte* oteA );
};
