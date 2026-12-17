#pragma once

// IntegerPrimitives.h: the SmallInteger primitives (IntegerPrimitives.cpp). The
// receiver is a SmallInteger, except for HashMultiply's. Most of them also
// accept a LargeInteger argument, and the arithmetic ones a Float; other
// arguments fail. Usually the bytecode loop does SmallInteger arithmetic and
// comparisons itself, so these run when the selector is performed, or when the
// argument isn't a SmallInteger.

#include "Primitive.h"

class IntegerPrimitives
{
public:
	// Arithmetic: #+, #-, #*, #/ (exact only), #// and #\\ (rounding towards
	// negative infinity) and #quo: (truncating)
	static Oop* Add( Oop* const sp, primargcount_t argCount );
	static Oop* Subtract( Oop* const sp, primargcount_t argCount );
	static Oop* Multiply( Oop* const sp, primargcount_t argCount );
	static Oop* Divide( Oop* const sp, primargcount_t argCount );
	static Oop* Div( Oop* const sp, primargcount_t argCount );
	static Oop* Mod( Oop* const sp, primargcount_t argCount );
	static Oop* Quo( Oop* const sp, primargcount_t argCount );

	// Comparisons: #= and the relational operators, where Cmp compares two
	// SmallIntegers and Lt says whether the receiver is less than a positive
	// LargeInteger
	static Oop* Equal( Oop* const sp, primargcount_t argCount );
	template <auto Cmp, bool Lt>
	static Oop* Compare( Oop* const sp, primargcount_t argCount );

	// Bit operations: #bitAnd:, #bitOr: and #bitXor: (Op works on the two
	// SmallInteger Oops), #bitShift:, #highBit, #lowBit, #anyMask: and #allMask:
	template <auto Op>
	static Oop* BitOp( Oop* const sp, primargcount_t argCount );
	static Oop* BitShift( Oop* const sp, primargcount_t argCount );
	static Oop* HighBit( Oop* const sp, primargcount_t argCount );
	static Oop* LowBit( Oop* const sp, primargcount_t argCount );
	static Oop* AnyMask( Oop* const sp, primargcount_t argCount );
	static Oop* AllMask( Oop* const sp, primargcount_t argCount );

	// #byteAt:, #printString, and Integer>>#hashMultiply (for a SmallInteger or
	// LargeInteger receiver)
	static Oop* ByteAt( Oop* const sp, primargcount_t argCount );
	static Oop* PrintString( Oop* const sp, primargcount_t argCount );
	static Oop* HashMultiply( Oop* const sp, primargcount_t argCount );

	// The Op of #bitXor:, named in the primitive table. It works on the two
	// SmallInteger Oops: a plain XOR would clear the tag bit, so the argument's
	// is removed first and the receiver's kept.
	static Oop BitXor( Oop receiver, Oop arg );
};
