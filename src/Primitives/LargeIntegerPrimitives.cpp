/******************************************************************************

	File: LargeIntegerPrimitives.cpp

	Description:

	The LargeInteger primitives (class LargeIntegerPrimitives). The arithmetic
	is in class LargeInteger (StInteger.cpp).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "Interpreter.h"

// Smalltalk classes
#include "StLargeInteger.h"
#include "StFloat.h"

#include "LargeIntegerPrimitives.h"

using namespace St;

///////////////////////////////////////////////////////////////////////////////
//  LargeInteger Bit Invert (complement)
//
//	Invert the bits of the 2's complement LargeInteger argument
//	The result may not be normalized!
//
Oop* LargeIntegerPrimitives::BitInvert( Oop* const sp, primargcount_t )
{
	LargeIntegerOte* oteLi = FromOop<LargeIntegerOte*>( *sp );

	if( LargeInteger::IsInt64( oteLi ) ) {
		StackResult::Signed64( sp, ~LargeInteger::Int64Value( oteLi ) );
		return sp;
	}

	LargeInteger* li = oteLi->m_location;

	size_t size = oteLi->WordSize();
	size_t invertedSize = size;

	LargeIntegerOte* oteInverted = LargeInteger::NewWithLimbs( invertedSize );
	LargeInteger* liInverted = oteInverted->m_location;
	for( auto i = 0u; i < size; i++ )
		liInverted->m_digits[ i ] = ~li->m_digits[ i ];

	oteInverted->BeImmutable();

	*sp = ToOop( oteInverted );
	ZeroCountTable::Add( (Ote*) oteInverted );
	return sp;
}

// The operands of a division primitive, if both have at most 64 bits and the
// processor can divide them: not by zero, nor the lowest 64-bit integer by -1,
// as that quotient has 65 bits
static bool Int64DivisionOperands( const Oop* sp, int64_t& dividend, int64_t& divisor )
{
	const LargeIntegerOte* oteDividend = FromOop<LargeIntegerOte*>( *( sp - 1 ) );
	if( !LargeInteger::IsInt64( oteDividend ) )
		return false;

	const Oop oopDivisor = *sp;
	if( IsIntegerObject( oopDivisor ) ) {
		divisor = IntegerValueOf( oopDivisor );
	} else {
		const LargeIntegerOte* oteDivisor = FromOop<LargeIntegerOte*>( oopDivisor );
		if( oteDivisor->m_oteClass != Pointers.ClassLargeInteger || !LargeInteger::IsInt64( oteDivisor ) )
			return false;
		divisor = LargeInteger::Int64Value( oteDivisor );
	}
	dividend = LargeInteger::Int64Value( oteDividend );
	return divisor != 0 && ( divisor != -1 || dividend != INT64_MIN );
}

// N.B. Only produces a result if division is exact, otherwise fails
Oop* LargeIntegerPrimitives::Divide( Oop* const sp, primargcount_t )
{
	int64_t dividend, divisor;
	if( Int64DivisionOperands( sp, dividend, divisor ) ) {
		if( dividend % divisor != 0 )
			return Primitive::Failure( _PrimitiveFailureCode::Unsuccessful );
		StackResult::Signed64( sp - 1, dividend / divisor );
		return sp - 1;
	}

	Oop oopV = *sp;
	LargeIntegerOte* oteU = FromOop<LargeIntegerOte*>( *( sp - 1 ) );
	liDiv_t quoAndRem;

	if( IsIntegerObject( oopV ) ) {
		SmallInteger v = IntegerValueOf( oopV );
		quoAndRem = LargeInteger::Divide( oteU, v );
	} else {
		LargeIntegerOte* oteV = FromOop<LargeIntegerOte*>( oopV );
		if( oteV->m_oteClass != Pointers.ClassLargeInteger )
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Divisor not an Integer

		quoAndRem = LargeInteger::Divide( oteU, oteV );
		// If divisor is greater than dividend, then the result is all
		// remainder. Of course the primitive cannot succeed in this case anyway
		if( quoAndRem.rem == ToOop( oteU ) ) {
			ASSERT( quoAndRem.quo == ZeroPointer );
			return Primitive::Failure( _PrimitiveFailureCode::Unsuccessful );
		}
	}

	Oop rem = LargeInteger::NormalizeIntermediateResult( quoAndRem.rem );
	if( rem == ZeroPointer ) {
		// Divided exactly, so we can succeed by pushing the normalized quotient
		Oop result = LargeInteger::NormalizeIntermediateResult( quoAndRem.quo );
		*( sp - 1 ) = result;
		ZeroCountTable::AddOop( result );
		return sp - 1;
	} else {
		// Must fail because the division was inexact. Smalltalk backup code
		// will create a fraction
		LargeInteger::DeallocateIntermediateResult( rem );
		LargeInteger::DeallocateIntermediateResult( quoAndRem.quo );
		return Primitive::Failure( _PrimitiveFailureCode::Unsuccessful );
	}
}

// Integer division with truncation towards zero
Oop* LargeIntegerPrimitives::Quo( Oop* const sp, primargcount_t )
{
	int64_t dividend, divisor;
	if( Int64DivisionOperands( sp, dividend, divisor ) ) {
		StackResult::Signed64( sp - 1, dividend / divisor );
		return sp - 1;
	}

	Oop oopV = *sp;
	LargeIntegerOte* oteU = FromOop<LargeIntegerOte*>( *( sp - 1 ) );
	liDiv_t quoAndRem;

	if( IsIntegerObject( oopV ) ) {
		SmallInteger v = IntegerValueOf( oopV );
		quoAndRem = LargeInteger::Divide( oteU, v );
	} else {
		LargeIntegerOte* oteV = FromOop<LargeIntegerOte*>( oopV );
		if( oteV->m_oteClass != Pointers.ClassLargeInteger )
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Divisor not an Integer

		quoAndRem = LargeInteger::Divide( oteU, oteV );
	}

	if( quoAndRem.rem != ToOop( oteU ) ) {
		LargeInteger::DeallocateIntermediateResult( quoAndRem.rem );

		Oop result = LargeInteger::NormalizeIntermediateResult( quoAndRem.quo );
		*( sp - 1 ) = result;
		ZeroCountTable::AddOop( result );
		return sp - 1;
	} else {
		// Divisor larger than dividend, quotient is zero
		*( sp - 1 ) = ZeroPointer;
		return sp - 1;
	}
}

static inline bool IsNegativeInteger( Oop oopInteger )
{
	if( IsIntegerObject( oopInteger ) )
		return IntegerValueOf( oopInteger ) < 0;
	LargeIntegerOte* oteLi = FromOop<LargeIntegerOte*>( oopInteger );
	return oteLi->m_location->SignDigit( oteLi ) < 0;
}

// Integer division with truncation towards negative infinity: LargeInteger>>#// (quotient) and LargeInteger>>#\\ (modulo).
// Computed from the truncating division (as for #quo:), corrected when the remainder is non-zero and its sign differs
// from the divisor's: the floored quotient is then one less, and the modulo is the remainder plus the divisor. Fails
// for a zero or non-integer divisor, leaving those to the Smalltalk code: then answers nullptr and sets failureCode.
template <bool Modulo>
static Oop* FloorDivide( Oop* const sp, _PrimitiveFailureCode& failureCode )
{
	Oop oopV = *sp;
	LargeIntegerOte* oteU = FromOop<LargeIntegerOte*>( *( sp - 1 ) );
	liDiv_t quoAndRem;

	if( IsIntegerObject( oopV ) ) {
		SmallInteger v = IntegerValueOf( oopV );
		if( v == 0 ) {
			failureCode = _PrimitiveFailureCode::IntegerDivideByZero;
			return nullptr;
		}
		quoAndRem = LargeInteger::Divide( oteU, v );
	} else {
		LargeIntegerOte* oteV = FromOop<LargeIntegerOte*>( oopV );
		if( oteV->m_oteClass != Pointers.ClassLargeInteger ) {
			failureCode = _PrimitiveFailureCode::InvalidParameter1; // Divisor not an Integer
			return nullptr;
		}
		quoAndRem = LargeInteger::Divide( oteU, oteV );
	}

	// If the divisor is larger than the dividend, LargeInteger::Divide answers a zero quotient and the receiver itself as the
	// remainder, which must not be deallocated
	const bool remIsReceiver = quoAndRem.rem == ToOop( oteU );
	Oop rem = remIsReceiver ? quoAndRem.rem : LargeInteger::NormalizeIntermediateResult( quoAndRem.rem );
	const bool correct = rem != ZeroPointer && IsNegativeInteger( rem ) != IsNegativeInteger( oopV );

	Oop result;
	if( Modulo ) {
		LargeInteger::DeallocateIntermediateResult( quoAndRem.quo );
		if( !correct ) {
			result = rem;
		} else {
			Oop sum;
			if( IsIntegerObject( rem ) ) {
				SmallInteger r = IntegerValueOf( rem );
				sum = IsIntegerObject( oopV )
						  ? Integer::NewSigned32( r + IntegerValueOf( oopV ) )
						  : ToOop( LargeInteger::Add( FromOop<LargeIntegerOte*>( oopV ), r ) );
			} else {
				LargeIntegerOte* oteRem = FromOop<LargeIntegerOte*>( rem );
				sum = IsIntegerObject( oopV )
						  ? ToOop( LargeInteger::Add( oteRem, IntegerValueOf( oopV ) ) )
						  : ToOop( LargeInteger::Add( oteRem, FromOop<LargeIntegerOte*>( oopV ) ) );
				if( !remIsReceiver )
					LargeInteger::DeallocateIntermediateResult( oteRem );
			}
			result = LargeInteger::NormalizeIntermediateResult( sum );
		}
	} else {
		if( !remIsReceiver )
			LargeInteger::DeallocateIntermediateResult( rem );
		Oop quo = LargeInteger::NormalizeIntermediateResult( quoAndRem.quo );
		if( !correct ) {
			result = quo;
		} else if( IsIntegerObject( quo ) ) {
			result = Integer::NewSigned32( IntegerValueOf( quo ) - 1 );
		} else {
			LargeIntegerOte* oteQuo = FromOop<LargeIntegerOte*>( quo );
			result = LargeInteger::NormalizeIntermediateResult( ToOop( LargeInteger::Sub( oteQuo, 1 ) ) );
			LargeInteger::DeallocateIntermediateResult( oteQuo );
		}
	}

	*( sp - 1 ) = result;
	if( result != ToOop( oteU ) )
		ZeroCountTable::AddOop( result );
	return sp - 1;
}

// LargeInteger>>#// - integer division with truncation towards negative infinity
Oop* LargeIntegerPrimitives::Div( Oop* const sp, primargcount_t )
{
	int64_t dividend, divisor;
	if( Int64DivisionOperands( sp, dividend, divisor ) ) {
		int64_t quotient = dividend / divisor;
		const int64_t remainder = dividend % divisor;
		if( remainder != 0 && ( remainder ^ divisor ) < 0 )
			quotient--;
		StackResult::Signed64( sp - 1, quotient );
		return sp - 1;
	}

	_PrimitiveFailureCode failureCode;
	Oop* result = FloorDivide<false>( sp, failureCode );
	return result ? result : Primitive::Failure( failureCode );
}

// LargeInteger>>#\\ - modulo, the remainder of integer division with truncation towards negative infinity
Oop* LargeIntegerPrimitives::Mod( Oop* const sp, primargcount_t )
{
	int64_t dividend, divisor;
	if( Int64DivisionOperands( sp, dividend, divisor ) ) {
		int64_t remainder = dividend % divisor;
		if( remainder != 0 && ( remainder ^ divisor ) < 0 )
			remainder += divisor;
		StackResult::Signed64( sp - 1, remainder );
		return sp - 1;
	}

	_PrimitiveFailureCode failureCode;
	Oop* result = FloorDivide<true>( sp, failureCode );
	return result ? result : Primitive::Failure( failureCode );
}

///////////////////////////////////////////////////////////////////////////////
//	Relational operator primitives for LargeIntegers
//
// Mainly defined using the Compare function template, but #= is a special case.

Oop* LargeIntegerPrimitives::Equal( Oop* const sp, primargcount_t )
{
	// We Implement this specially, because the generic comparison template does more work than necessary for equality comparison - this is about 20% faster
	Oop argPointer = *sp;

	if( IsIntegerObject( argPointer ) ) {
		// SmallIntegers cannot be equal to a normalized large integers
		*( sp - 1 ) = ToOop( Pointers.False );
		return sp - 1;
	} else {
		LargeIntegerOte* oteReceiver = FromOop<LargeIntegerOte*>( *( sp - 1 ) );
		LargeIntegerOte* oteArg = FromOop<LargeIntegerOte*>( argPointer );
		if( oteReceiver != oteArg ) {
			if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
				const size_t receiverSize = oteReceiver->Size();
				if( receiverSize != oteArg->Size() ) {
					// Different sizes, cannot be equal if both normalized
					*( sp - 1 ) = ToOop( Pointers.False );
					return sp - 1;
				} else {
					// If the same size, we can just memcmp the content. Has to be identical to be equal.
					// This will account correctly for +/-ve

					const uint32_t* receiver = oteReceiver->m_location->m_digits;
					const uint32_t* arg = oteArg->m_location->m_digits;

					const auto words = receiverSize / sizeof( uint32_t );
					for( auto i = 0u; i < words; i++ ) {
						if( receiver[ i ] != arg[ i ] ) {
							*( sp - 1 ) = ToOop( Pointers.False );
							return sp - 1;
						}
					}

					*( sp - 1 ) = ToOop( Pointers.True );
					return sp - 1;
				}
			}
		} else {
			// Identical
			*( sp - 1 ) = ToOop( Pointers.True );
			return sp - 1;
		}
	}

	return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); /* Arg not an integer, fall back on Smalltalk code*/
}

///////////////////////////////////////////////////////////////////////////////
//	Bit shifting

Oop* LargeIntegerPrimitives::BitShift( Oop* const sp, primargcount_t )
{
	Oop argPointer = *sp;
	if( IsIntegerObject( argPointer ) ) {
		SmallInteger shift = IntegerValueOf( argPointer );
		LargeIntegerOte* oteReceiver = FromOop<LargeIntegerOte*>( *( sp - 1 ) );

		if( shift < 0 ) {
			// Right shift
			if( LargeInteger::IsInt64( oteReceiver ) ) {
				// Shifting by 63 or more places leaves only the sign
				StackResult::Signed64( sp - 1, LargeInteger::Int64Value( oteReceiver ) >> ( shift < -63 ? 63 : -shift ) );
				return sp - 1;
			}

			// Note that LargeInteger::RightShift() may answer SmallInteger.
			Oop oopShifted = LargeInteger::RightShift( oteReceiver, -shift );
			Oop result = LargeInteger::NormalizeIntermediateResult( oopShifted );
			*( sp - 1 ) = result;
			ZeroCountTable::AddOop( result );
		} else {
			if( shift > 0 ) {
				if( shift < 64 && LargeInteger::IsInt64( oteReceiver ) ) {
					const int64_t value = LargeInteger::Int64Value( oteReceiver );
					const int64_t shifted = value << shift;
					// Otherwise the result has more than 64 bits
					if( shifted >> shift == value ) {
						StackResult::Signed64( sp - 1, shifted );
						return sp - 1;
					}
				}

				// Left shift - can't possibly answer SmallInteger
				LargeIntegerOte* oteShifted = LargeInteger::LeftShift( oteReceiver, shift );
				Oop result = LargeInteger::NormalizeIntermediateResult( oteShifted );
				*( sp - 1 ) = result;
				ZeroCountTable::AddOop( result );
			}
			// else, shift == 0, drop through to answer receiver
		}
		// Interpreter::CheckReferences();
		return sp - 1;
	} else {
		// shift MUST be a SmallInteger
		Ote* oteArg = FromOop<Ote*>( argPointer );
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

Oop* LargeIntegerPrimitives::HighBit( Oop* const sp, primargcount_t )
{
	LargeIntegerOte* oteReceiver = FromOop<LargeIntegerOte*>( *sp );

	LargeInteger* liReceiver = oteReceiver->m_location;
	size_t i = oteReceiver->WordSize() - 1;
	uint32_t digit = liReceiver->m_digits[ i ];
	if( static_cast<int32_t>( digit ) >= 0 ) {
		// Integers should be normalized, and this would mean that a LargeInteger cannot be zero, nor can it's bottom limb be zero.
		// However, it is possible to construct an unnormalized LargeInteger, or encounter one that is an intermediate result. In
		// order to allow these unnormalized values to be printed successfully, we need to loop until we find a non-zero limb, or
		// run out of limbs.

		while( digit == 0 ) {
			if( i > 0 ) {
				digit = liReceiver->m_digits[ --i ];
			} else {
				*sp = ZeroPointer;
				return sp;
			}
		}

		unsigned long index;
		_BitScanReverse( &index, digit );
		// For very large integers that high bit index could overflow the SmallInteger range
		StackResult::Unsigned64( sp, static_cast<uint64_t>( i ) * 32 + index + 1 );
		return sp;
	} else {
		// Negative, undefined
		return Primitive::Failure( _PrimitiveFailureCode::NotSupported ); // Negative receiver
	}
}

Oop* LargeIntegerPrimitives::AsFloat( Oop* const sp, primargcount_t )
{
	LargeIntegerOte* oteReceiver = FromOop<LargeIntegerOte*>( *sp );
	LargeInteger* liReceiver = oteReceiver->m_location;
	const size_t size = oteReceiver->WordSize();
	if( size <= 2 ) {
		FloatOte* oteResult = Float::New();
		oteResult->m_location->m_fValue = size <= 1
											  ? static_cast<double>( *reinterpret_cast<int32_t*>( liReceiver->m_digits ) )
											  : static_cast<double>( *reinterpret_cast<int64_t*>( liReceiver->m_digits ) );
		*sp = ToOop( oteResult );
		ZeroCountTable::Add( reinterpret_cast<Ote*>( oteResult ) );
		return sp;
	} else
		return Primitive::Failure( _PrimitiveFailureCode::FloatInexactReult );
}

///////////////////////////////////////////////////////////////////////////////
// The operations that the templated primitives apply (LargeIntegerPrimitives.h)

Oop LargeIntegerPrimitives::Mul( const LargeIntegerOte* oteOuter, const LargeIntegerOte* oteInner )
{
	const LargeInteger* liOuter = oteOuter->m_location;
	size_t outerSize = oteOuter->WordSize();
	const LargeInteger* liInner = oteInner->m_location;
	size_t innerSize = oteInner->WordSize();

	// The algorithm is substantially faster if the outer loop is shorter
	return outerSize > innerSize ? LargeInteger::Mul( liInner, innerSize, liOuter, outerSize ) : LargeInteger::Mul( liOuter, outerSize, liInner, innerSize );
}

Oop LargeIntegerPrimitives::MulSingle( const LargeIntegerOte* oteInner, SmallInteger outerDigit )
{
	return LargeInteger::Mul( oteInner, outerDigit );
}

bool LargeIntegerPrimitives::MulInt64( int64_t a, int64_t b, int64_t& result )
{
	return !_mul_overflow_i64( a, b, &result );
}

LargeIntegerOte* LargeIntegerPrimitives::Add( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB )
{
	return LargeInteger::Add( oteA, oteB );
}

LargeIntegerOte* LargeIntegerPrimitives::AddSingle( const LargeIntegerOte* oteA, SmallInteger b )
{
	return LargeInteger::Add( oteA, b );
}

bool LargeIntegerPrimitives::AddInt64( int64_t a, int64_t b, int64_t& result )
{
	return !_add_overflow_i64( 0, a, b, &result );
}

LargeIntegerOte* LargeIntegerPrimitives::Sub( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB )
{
	return LargeInteger::Sub( oteA, oteB );
}

LargeIntegerOte* LargeIntegerPrimitives::SubSingle( const LargeIntegerOte* oteA, SmallInteger b )
{
	return LargeInteger::Sub( oteA, b );
}

bool LargeIntegerPrimitives::SubInt64( int64_t a, int64_t b, int64_t& result )
{
	return !_sub_overflow_i64( 0, a, b, &result );
}

Oop LargeIntegerPrimitives::BitAnd( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB )
{
	return LargeInteger::BitAnd( oteA, oteB );
}

Oop LargeIntegerPrimitives::BitAndSingle( const LargeIntegerOte* oteA, SmallInteger mask )
{
	return LargeInteger::BitAnd( oteA, mask );
}

bool LargeIntegerPrimitives::BitAndInt64( int64_t a, int64_t b, int64_t& result )
{
	result = a & b;
	return true;
}

LargeIntegerOte* LargeIntegerPrimitives::BitOr( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB )
{
	return LargeInteger::BitOr( oteA, oteB );
}

LargeIntegerOte* LargeIntegerPrimitives::BitOrSingle( const LargeIntegerOte* oteA, SmallInteger mask )
{
	return LargeInteger::BitOr( oteA, mask );
}

bool LargeIntegerPrimitives::BitOrInt64( int64_t a, int64_t b, int64_t& result )
{
	result = a | b;
	return true;
}

LargeIntegerOte* LargeIntegerPrimitives::BitXor( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB )
{
	return LargeInteger::BitXor( oteA, oteB );
}

LargeIntegerOte* LargeIntegerPrimitives::BitXorSingle( const LargeIntegerOte* oteA, SmallInteger mask )
{
	return LargeInteger::BitXor( oteA, mask );
}

bool LargeIntegerPrimitives::BitXorInt64( int64_t a, int64_t b, int64_t& result )
{
	result = a ^ b;
	return true;
}

Oop LargeIntegerPrimitives::Negate( const LargeIntegerOte* oteA )
{
	return LargeInteger::Negate( oteA );
}

Oop LargeIntegerPrimitives::Normalize( LargeIntegerOte* oteA )
{
	return LargeInteger::Normalize( oteA );
}

///////////////////////////////////////////////////////////////////////////////
// The templated primitives, and their instantiations in the primitive table

// Template for operations where the result is zero if the argument is SmallInteger zero
template <auto Op, auto OpSingle, auto OpInt64>
Oop* LargeIntegerPrimitives::AbsorbingZeroOp( Oop* const sp, primargcount_t )
{
	Oop oopArg = *sp;
	const LargeIntegerOte* oteReceiver = FromOop<const LargeIntegerOte*>( *( sp - 1 ) );
	Oop result;

	if( IsIntegerObject( oopArg ) ) {
		SmallInteger arg = IntegerValueOf( oopArg );
		if( arg != 0 ) {
			int64_t int64Result;
			if( LargeInteger::IsInt64( oteReceiver ) && OpInt64( LargeInteger::Int64Value( oteReceiver ), arg, int64Result ) ) {
				StackResult::Signed64( sp - 1, int64Result );
				return sp - 1;
			}
			result = OpSingle( oteReceiver, arg );
		} else {
			// Operand is zero, so result is zero
			*( sp - 1 ) = ZeroPointer;
			return sp - 1;
		}
	} else {
		const LargeIntegerOte* oteArg = FromOop<const LargeIntegerOte*>( oopArg );
		if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
			int64_t int64Result;
			if( LargeInteger::IsInt64( oteReceiver ) && LargeInteger::IsInt64( oteArg )
				&& OpInt64( LargeInteger::Int64Value( oteReceiver ), LargeInteger::Int64Value( oteArg ), int64Result ) ) {
				StackResult::Signed64( sp - 1, int64Result );
				return sp - 1;
			}
			result = Op( oteReceiver, oteArg );
		} else
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}

	// Normalize and return
	result = LargeInteger::NormalizeIntermediateResult( result );
	*( sp - 1 ) = result;
	ZeroCountTable::AddOop( result );

	return sp - 1;
}

//	Template for operations for which the result is the receiver if the operand is SmallInteger zero
template <auto Op, auto OpSingle, auto OpInt64>
Oop* LargeIntegerPrimitives::IdentityZeroOp( Oop* const sp, primargcount_t )
{
	Oop oopArg = *sp;
	const LargeIntegerOte* oteReceiver = FromOop<const LargeIntegerOte*>( *( sp - 1 ) );

	if( IsIntegerObject( oopArg ) ) {
		SmallInteger arg = IntegerValueOf( oopArg );
		if( arg != 0 ) {
			int64_t int64Result;
			if( LargeInteger::IsInt64( oteReceiver ) && OpInt64( LargeInteger::Int64Value( oteReceiver ), arg, int64Result ) ) {
				StackResult::Signed64( sp - 1, int64Result );
				return sp - 1;
			}

			auto result = OpSingle( oteReceiver, arg );
			// Normalize and return
			Oop oopResult = LargeInteger::NormalizeIntermediateResult( result );
			*( sp - 1 ) = oopResult;
			ZeroCountTable::AddOop( oopResult );
			return sp - 1;
		} else {
			// Operand is zero, so result is receiver
			return sp - 1;
		}
	} else {
		const LargeIntegerOte* oteArg = FromOop<const LargeIntegerOte*>( oopArg );
		if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
			int64_t int64Result;
			if( LargeInteger::IsInt64( oteReceiver ) && LargeInteger::IsInt64( oteArg )
				&& OpInt64( LargeInteger::Int64Value( oteReceiver ), LargeInteger::Int64Value( oteArg ), int64Result ) ) {
				StackResult::Signed64( sp - 1, int64Result );
				return sp - 1;
			}

			auto result = Op( oteReceiver, oteArg );
			// Normalize and return
			Oop oopResult = LargeInteger::NormalizeIntermediateResult( result );
			*( sp - 1 ) = oopResult;
			ZeroCountTable::AddOop( oopResult );
			return sp - 1;
		} else
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

//////////////////////////////////////////////////////////////////////////////
//	Compare two large integers, answering
//	-ve for a < b, 0 for a = b, +ve for a > b

template <bool Lt, bool Eq>
static bool CompareLargeIntegers( const LargeIntegerOte* oteA, const LargeIntegerOte* oteB )
{
	const LargeInteger* liA = oteA->m_location;
	const LargeInteger* liB = oteB->m_location;

	const auto aSign = liA->Sign( oteA );
	const auto bSign = liB->Sign( oteB );

	// Compiler will optimize this to one comparison, and two conditional jumps
	if( aSign < bSign )
		return Lt;
	if( aSign > bSign )
		return !Lt;

	// Same sign

	const auto ai = oteA->WordSize();
	const auto bi = oteB->WordSize();

	if( ai == bi ) {
		ptrdiff_t i = ai - 1;
		// Same sign and size: Compare words (same sign, so comparison can be unsigned)
		do {
			const auto digitA = liA->m_digits[ i ];
			const auto digitB = liB->m_digits[ i ];
			// Again single comparison, two conditional jumps
			if( digitA < digitB )
				return Lt;
			if( digitA > digitB )
				return !Lt;
		} while( --i >= 0 );

		// Equal - same sign, same size, all limbs same
		return Eq;
	} else {
		// Same sign, different lengths, can compare based on number of limbs
		return ( ( static_cast<ptrdiff_t>( ai ) - static_cast<ptrdiff_t>( bi ) ) * aSign ) < 0 ? Lt : !Lt;
	}
}

template <bool Lt, bool Eq>
Oop* LargeIntegerPrimitives::Compare( Oop* const sp, primargcount_t )
{
	Oop argPointer = *sp;
	LargeIntegerOte* oteReceiver = FromOop<LargeIntegerOte*>( *( sp - 1 ) );

	if( IsIntegerObject( argPointer ) ) {
		// SmallInteger argument, which is lesser depends on sign of receiver only because,
		// since LargeIntegers are always normalized, any negative LargeInteger must be less
		// than any SmallInteger, and any positive LargeInteger must be greater than any SmallInteger
		// SmallIntegers can never be equal to normalized large integers
		const auto sign = oteReceiver->m_location->SignDigit( oteReceiver );
		*( sp - 1 ) = ToOop( ( sign < 0 ? Lt : !Lt ) ? Pointers.True : Pointers.False );
		return sp - 1;
	} else {
		LargeIntegerOte* oteArg = FromOop<LargeIntegerOte*>( argPointer );
		if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
			bool cmp = CompareLargeIntegers<Lt, Eq>( oteReceiver, oteArg );
			*( sp - 1 ) = ToOop( cmp ? Pointers.True : Pointers.False );
			return sp - 1;
		} else
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); /* Arg not an integer, fall back on Smalltalk code*/
	}
}

template <auto Op>
Oop* LargeIntegerPrimitives::UnaryOp( Oop* const sp, primargcount_t )
{
	Oop oopResult = Op( FromOop<LargeIntegerOte*>( *sp ) );
	*sp = oopResult;
	ZeroCountTable::AddOop( oopResult );
	return sp;
}

template Oop* LargeIntegerPrimitives::AbsorbingZeroOp<LargeIntegerPrimitives::Mul, LargeIntegerPrimitives::MulSingle, LargeIntegerPrimitives::MulInt64>( Oop* const, primargcount_t );
template Oop* LargeIntegerPrimitives::AbsorbingZeroOp<LargeIntegerPrimitives::BitAnd, LargeIntegerPrimitives::BitAndSingle, LargeIntegerPrimitives::BitAndInt64>( Oop* const, primargcount_t );

template Oop* LargeIntegerPrimitives::IdentityZeroOp<LargeIntegerPrimitives::Add, LargeIntegerPrimitives::AddSingle, LargeIntegerPrimitives::AddInt64>( Oop* const, primargcount_t );
template Oop* LargeIntegerPrimitives::IdentityZeroOp<LargeIntegerPrimitives::Sub, LargeIntegerPrimitives::SubSingle, LargeIntegerPrimitives::SubInt64>( Oop* const, primargcount_t );
template Oop* LargeIntegerPrimitives::IdentityZeroOp<LargeIntegerPrimitives::BitOr, LargeIntegerPrimitives::BitOrSingle, LargeIntegerPrimitives::BitOrInt64>( Oop* const, primargcount_t );
template Oop* LargeIntegerPrimitives::IdentityZeroOp<LargeIntegerPrimitives::BitXor, LargeIntegerPrimitives::BitXorSingle, LargeIntegerPrimitives::BitXorInt64>( Oop* const, primargcount_t );

template Oop* LargeIntegerPrimitives::Compare<true, false>( Oop* const, primargcount_t );
template Oop* LargeIntegerPrimitives::Compare<false, false>( Oop* const, primargcount_t );
template Oop* LargeIntegerPrimitives::Compare<true, true>( Oop* const, primargcount_t );
template Oop* LargeIntegerPrimitives::Compare<false, true>( Oop* const, primargcount_t );

template Oop* LargeIntegerPrimitives::UnaryOp<LargeIntegerPrimitives::Normalize>( Oop* const, primargcount_t );
template Oop* LargeIntegerPrimitives::UnaryOp<LargeIntegerPrimitives::Negate>( Oop* const, primargcount_t );
