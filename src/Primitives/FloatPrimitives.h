#pragma once

// FloatPrimitives.h: the Float primitives (FloatPrimitives.cpp). The receiver
// is a Float, except for AsFloat's, which is a SmallInteger. The binary
// operations and comparisons also accept a SmallInteger argument; other
// arguments fail.

#include "Primitive.h"

class FloatPrimitives
{
public:
	// Arithmetic: Op takes the two values (the standard library's arithmetic
	// function objects, Atan2 or Pow)
	template <auto Op>
	static Oop* BinaryOp( Oop* const sp, primargcount_t argCount );

	// The relational operators and #=: Pred compares the two values; a NaN
	// compares false with everything
	template <auto Pred>
	static Oop* Compare( Oop* const sp, primargcount_t argCount );

	// The functions of one value: Op answers the result
	template <auto Op>
	static Oop* UnaryOp( Oop* const sp, primargcount_t argCount );

	// #truncated, #floor and #ceiling, answering an Integer: Op rounds the value.
	// A NaN, an infinity, or a value that needs more than 64 bits fails.
	template <auto Op>
	static Oop* TruncationOp( Oop* const sp, primargcount_t argCount );

	// #timesTwoPower:, #exponent and #fpClass
	static Oop* TimesTwoPower( Oop* const sp, primargcount_t argCount );
	static Oop* Exponent( Oop* const sp, primargcount_t argCount );
	static Oop* Classify( Oop* const sp, primargcount_t argCount );

	// SmallInteger>>#asFloat
	static Oop* AsFloat( Oop* const sp, primargcount_t argCount );

	// The operations that the templated primitives apply, named in the
	// primitive table. They take their arguments by reference, as the standard
	// library's function objects do: by value, the compiler aligns the stack in
	// every unary primitive that calls a library function. Truncations,
	// rounding towards zero, negative infinity or positive infinity:
	static double Truncate( const double& x );
	static double Floor( const double& x );
	static double Ceiling( const double& x );
	// Binary operations:
	static double Atan2( const double& y, const double& x );
	static double Pow( const double& x, const double& y );
	// Unary operations:
	static double Sin( const double& x );
	static double Cos( const double& x );
	static double Tan( const double& x );
	static double ArcSin( const double& x );
	static double ArcCos( const double& x );
	static double ArcTan( const double& x );
	static double Exp( const double& x );
	static double Log( const double& x );
	static double Log10( const double& x );
	static double Sqrt( const double& x );
	static double Abs( const double& x );
	static double Negated( const double& x );
	static double FractionPart( const double& x );
	static double IntegerPart( const double& x );
};
