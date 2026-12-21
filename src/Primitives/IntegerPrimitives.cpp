// IntegerPrimitives.cpp: the SmallInteger primitives (IntegerPrimitives.h), and
// the instantiations of their templates for the primitive table.

#include "pch.h"
#include "Ist.h"

#include "IntegerPrimitives.h"
#include "LargeIntegerPrimitives.h"
#include "ObjectMemory.h"
#include "StackResult.h"
#include "StFloat.h"
#include "StLargeInteger.h"
#include "StString.h"
#include "VmPointers.h"

#include <charconv>

using namespace St;

Oop* IntegerPrimitives::Equal( Oop* const sp, primargcount_t )
{
	Oop arg = *sp;
	if( !IsIntegerObject( arg ) ) {
		Ote* oteArg = FromOop<Ote*>( arg );
		if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
			// LargeIntegers and Integers are never equal
			*( sp - 1 ) = ToOop( Pointers.False );
			return sp - 1;
		} else
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	} else {
		Oop receiver = *( sp - 1 );
		// We can perform the comparisons without shifting away the SmallInteger bit since it always 1
		*( sp - 1 ) = ToOop( receiver == arg ? Pointers.True : Pointers.False );
		return sp - 1;
	}
}

// A hash has 30 bits, whatever the range of SmallIntegers, because the image
// computes the same hashes and has collections filled by them
static constexpr uint32_t HashMask = 0x3FFFFFFF;

// Uses the low 64 bits. The upper half of those only counts where it isn't a copy
// of the sign, so an integer of up to 32 bits has the hash of its low half.
Oop* IntegerPrimitives::HashMultiply( Oop* const sp, primargcount_t )
{
	Oop receiver = *sp;
	uint32_t low, high, sign;
	if( IsIntegerObject( receiver ) ) {
		const SmallInteger value = IntegerValueOf( receiver );
		low = static_cast<uint32_t>( value );
		high = static_cast<uint32_t>( value >> 32 );
		sign = static_cast<uint32_t>( value >> 63 );
	} else {
		const LargeIntegerOte* oteReceiver = FromOop<LargeIntegerOte*>( receiver );
		const LargeInteger* integer = oteReceiver->m_location;
		sign = static_cast<uint32_t>( integer->SignBit( oteReceiver ) );
		low = integer->m_digits[ 0 ];
		high = LargeInteger::DigitCount( oteReceiver ) > 1 ? integer->m_digits[ 1 ] : sign;
	}
	*sp = IntegerObjectOf( ( ( low ^ high ^ sign ) * 48271 ) & HashMask );
	return sp;
}

//////////////////////////////////////////////////////////////////////////////;
// SmallInteger Bit Manipulation Primitives

// One of the 32-bit digits of an integer, extended with its sign
static uint32_t DigitOf( int64_t value, size_t index )
{
	return static_cast<uint32_t>( value >> ( index < 2 ? index * 32 : 63 ) );
}

Oop* IntegerPrimitives::AnyMask( Oop* const sp, primargcount_t )
{
	Oop receiver = *( sp - 1 );
	Oop arg = *sp;
	if( IsIntegerObject( arg ) ) {
		// We can perform the comparisons without shifting away the SmallInteger bit since it always 1
		*( sp - 1 ) = ToOop( ( receiver & arg ) != ZeroPointer ? Pointers.True : Pointers.False );
		return sp - 1;
	} else {
		LargeIntegerOte* oteArg = FromOop<LargeIntegerOte*>( arg );
		if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
			const SmallInteger r = IntegerValueOf( receiver );
			const uint32_t* digits = oteArg->m_location->m_digits;
			const size_t size = LargeInteger::DigitCount( oteArg );
			bool isAnySet = false;
			for( size_t i = 0; i < size && !isAnySet; i++ )
				isAnySet = ( DigitOf( r, i ) & digits[ i ] ) != 0;
			*( sp - 1 ) = ToOop( isAnySet ? Pointers.True : Pointers.False );
			return sp - 1;
		} else
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Unhandled argument type
	}
}

Oop* IntegerPrimitives::AllMask( Oop* const sp, primargcount_t )
{
	Oop receiver = *( sp - 1 );
	Oop arg = *sp;
	if( IsIntegerObject( arg ) ) {
		// We can perform the comparisons without shifting away the SmallInteger bit since it always 1
		*( sp - 1 ) = ToOop( ( receiver & arg ) == arg ? Pointers.True : Pointers.False );
		return sp - 1;
	} else {
		LargeIntegerOte* oteArg = FromOop<LargeIntegerOte*>( arg );
		if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
			const SmallInteger r = IntegerValueOf( receiver );
			const uint32_t* digits = oteArg->m_location->m_digits;
			const size_t size = LargeInteger::DigitCount( oteArg );
			bool areAllSet = true;
			for( size_t i = 0; i < size && areAllSet; i++ )
				areAllSet = ( DigitOf( r, i ) & digits[ i ] ) == digits[ i ];
			*( sp - 1 ) = ToOop( areAllSet ? Pointers.True : Pointers.False );
			return sp - 1;
		} else
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Unhandled argument type
	}
}

Oop* IntegerPrimitives::LowBit( Oop* const sp, primargcount_t )
{
	// The Oop without its SmallInteger flag is twice the value, so the bit's index
	// is the answer. It is 0 for 0, for which the function doesn't set it.
	unsigned long index = 0;
	_BitScanForward64( &index, *sp ^ 1 );
	*sp = IntegerObjectOf( index );
	return sp;
}

Oop* IntegerPrimitives::HighBit( Oop* const sp, primargcount_t )
{
	Oop oopInteger = *sp;
	SmallInteger value = static_cast<SmallInteger>( oopInteger );
	if( value >= 0 ) {
		unsigned long index;
		_BitScanReverse64( &index, oopInteger );
		*sp = IntegerObjectOf( index );
		return sp;
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::IntegerOutOfRange ); // Negative receiver
	}
}

// BitShift implements #bitShift: for SmallIntegers. The receiver is always a SmallInteger. The primitive fails if
// the argument isn't a SmallInteger, or if the result of a left shift has more than 64 bits
// (Smalltalk then answers it). A right shift is arithmetic, so negative receivers round towards negative infinity.
Oop* IntegerPrimitives::BitShift( Oop* const sp, primargcount_t )
{
	Oop arg = *sp;
	if( !IsIntegerObject( arg ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );

	const int64_t value = IntegerValueOf( *( sp - 1 ) );
	const SmallInteger shift = IntegerValueOf( arg );
	if( shift < 0 ) {
		// Shifting right by 63 or more places leaves only the sign
		*( sp - 1 ) = IntegerObjectOf( value >> ( shift < -63 ? 63 : -shift ) );
		return sp - 1;
	}
	if( value == 0 ) {
		*( sp - 1 ) = ZeroPointer;
		return sp - 1;
	}
	const int64_t shifted = shift < 64 ? value << shift : 0;
	if( shift >= 64 || shifted >> shift != value )
		return Primitive::Failure( _PrimitiveFailureCode::IntegerOverflow );
	StackResult::Signed64( sp - 1, shifted );
	return sp - 1;
}

//////////////////////////////////////////////////////////////////////////////;
// SmallInteger Arithmetic Primitives

Oop* IntegerPrimitives::Add( Oop* const sp, primargcount_t )
{
	Oop receiver = *( sp - 1 );
	Oop arg = *sp;
	if( !IsIntegerObject( arg ) ) {
		LargeIntegerOte* oteArg = FromOop<LargeIntegerOte*>( arg );
		if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
			SmallInteger r = IntegerValueOf( receiver );
			int64_t result;
			if( LargeInteger::IsInt64( oteArg ) && LargeIntegerPrimitives::AddInt64( r, LargeInteger::Int64Value( oteArg ), result ) ) {
				StackResult::Signed64( sp - 1, result );
				return sp - 1;
			}

			if( r != 0 ) {
				LargeIntegerOte* oteResult = LargeInteger::Add( oteArg, r );
				// Normalize and return
				Oop oopResult = LargeInteger::NormalizeIntermediateResult( oteResult );
				*( sp - 1 ) = oopResult;
				ZeroCountTable::AddOop( oopResult );
				return sp - 1;
			} else {
				*( sp - 1 ) = ToOop( oteArg );
				return sp - 1;
			}
		} else if( oteArg->m_oteClass == Pointers.ClassFloat ) {
			double floatA = reinterpret_cast<FloatOte*>( oteArg )->m_location->m_fValue;
			double floatR = static_cast<double>( IntegerValueOf( receiver ) );
			FloatOte* oteResult = Float::New( floatR + floatA );
			*( sp - 1 ) = ToOop( oteResult );
			ZeroCountTable::Add( reinterpret_cast<Ote*>( oteResult ) );
			return sp - 1;
		} else
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Unhandled argument type
	} else {
		// We can do this more efficiently in assembler because we can access the overflow flag safely and efficiently
		// However this doesn't matter much because this code path is only ever used when #perform'ing SmallInteger>>+
		// Usually SmallInteger addition is performed inline in the bytecode interpreter

		int64_t r = IntegerValueOf( receiver );
		int64_t a = IntegerValueOf( arg );

		StackResult::Signed64( sp - 1, r + a );
		return sp - 1;
	}
}

Oop* IntegerPrimitives::Subtract( Oop* const sp, primargcount_t )
{
	Oop receiver = *( sp - 1 );
	Oop arg = *sp;
	if( !IsIntegerObject( arg ) ) {
		Ote* oteArg = FromOop<Ote*>( arg );
		if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
			const LargeIntegerOte* oteOperand = reinterpret_cast<LargeIntegerOte*>( oteArg );
			SmallInteger r = IntegerValueOf( receiver );
			int64_t result;
			if( LargeInteger::IsInt64( oteOperand ) && LargeIntegerPrimitives::SubInt64( r, LargeInteger::Int64Value( oteOperand ), result ) ) {
				StackResult::Signed64( sp - 1, result );
				return sp - 1;
			}

			// More than 64 bits, so the negated argument is never a SmallInteger
			Oop oopResult = LargeInteger::Negate( oteOperand );
			if( r != 0 ) {
				LargeIntegerOte* oteNegatedArg = FromOop<LargeIntegerOte*>( oopResult );
				oopResult = LargeInteger::NormalizeIntermediateResult( LargeInteger::Add( oteNegatedArg, r ) );
				LargeInteger::DeallocateIntermediateResult( oteNegatedArg );
			}
			*( sp - 1 ) = oopResult;
			ZeroCountTable::AddOop( oopResult );
			return sp - 1;
		} else if( oteArg->m_oteClass == Pointers.ClassFloat ) {
			double floatA = reinterpret_cast<FloatOte*>( oteArg )->m_location->m_fValue;
			double floatR = static_cast<double>( IntegerValueOf( receiver ) );
			FloatOte* oteResult = Float::New( floatR - floatA );
			*( sp - 1 ) = ToOop( oteResult );
			ZeroCountTable::Add( reinterpret_cast<Ote*>( oteResult ) );
			return sp - 1;
		} else
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Unhandled argument type
	} else {
		// We can do this more efficiently in assembler because we can access the overflow flag safely and efficiently
		// However this doesn't matter much because this code path is only ever used when #perform'ing SmallInteger>>+
		// Usually SmallInteger addition is performed inline in the bytecode interpreter

		int64_t r = IntegerValueOf( receiver );
		int64_t a = IntegerValueOf( arg );
		StackResult::Signed64( sp - 1, r - a );
		return sp - 1;
	}
}

Oop* IntegerPrimitives::Multiply( Oop* const sp, primargcount_t )
{
	Oop receiver = *( sp - 1 );
	Oop arg = *sp;
	if( !IsIntegerObject( arg ) ) {
		LargeIntegerOte* oteArg = FromOop<LargeIntegerOte*>( arg );
		if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
			SmallInteger r = IntegerValueOf( receiver );
			int64_t result;
			if( LargeInteger::IsInt64( oteArg ) && LargeIntegerPrimitives::MulInt64( r, LargeInteger::Int64Value( oteArg ), result ) ) {
				StackResult::Signed64( sp - 1, result );
				return sp - 1;
			}

			if( r != 0 ) {
				// Normalize and return
				Oop oopResult = LargeInteger::NormalizeIntermediateResult( LargeInteger::Mul( oteArg, r ) );
				*( sp - 1 ) = oopResult;
				ZeroCountTable::AddOop( oopResult );
				return sp - 1;
			} else {
				*( sp - 1 ) = ZeroPointer;
				return sp - 1;
			}
		} else if( oteArg->m_oteClass == Pointers.ClassFloat ) {
			double floatA = reinterpret_cast<FloatOte*>( oteArg )->m_location->m_fValue;
			double floatR = static_cast<double>( IntegerValueOf( receiver ) );
			FloatOte* oteResult = Float::New( floatR * floatA );
			*( sp - 1 ) = ToOop( oteResult );
			ZeroCountTable::Add( reinterpret_cast<Ote*>( oteResult ) );
			return sp - 1;
		} else
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	} else {
		// We can do this more efficiently in assembler because we can access the overflow flag safely and efficiently
		// However this doesn't matter much because this code path is only ever used when #perform'ing SmallInteger>>*
		// Usually SmallInteger multiplication is performed inline in the bytecode interpreter

		SmallInteger r = IntegerValueOf( receiver );
		SmallInteger a = IntegerValueOf( arg );
		int64_t result;
		Oop oopResult = LargeIntegerPrimitives::MulInt64( r, a, result )
							? Integer::NewSigned64( result )
							: LargeInteger::NormalizeIntermediateResult( LargeInteger::Mul( static_cast<int64_t>( r ), static_cast<int64_t>( a ) ) );
		*( sp - 1 ) = oopResult;
		ZeroCountTable::AddOop( oopResult );
		return sp - 1;
	}
}

// Is it the absolute value of the smallest SmallInteger? It is the only
// LargeInteger that isn't larger in magnitude than every SmallInteger.
static bool IsNegatedMinSmallInteger( const LargeIntegerOte* oteLi )
{
	return LargeInteger::IsInt64( oteLi ) && LargeInteger::Int64Value( oteLi ) == -static_cast<int64_t>( MinSmallInteger );
}

Oop* IntegerPrimitives::Divide( Oop* const sp, primargcount_t )
{
	Oop receiver = *( sp - 1 );
	Oop arg = *sp;
	if( !IsIntegerObject( arg ) ) {
		LargeIntegerOte* oteArg = FromOop<LargeIntegerOte*>( arg );
		if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
			// Dividing a SmallInteger by a large on. The primitive can only succeed in a couple of boundary cases
			// 1. The receiver is zero. Zero divided by anything is zero.
			// 2. The receiver is the largest negative SmallInteger, and the argument is its absolute value, result is -1
			if( receiver == ZeroPointer ) {
				*( sp - 1 ) = ZeroPointer;
				return sp - 1;
			} else if( receiver == IntegerObjectOf( MinSmallInteger ) && IsNegatedMinSmallInteger( oteArg ) ) {
				*( sp - 1 ) = MinusOnePointer;
				return sp - 1;
			}
			// else any other large integer divisor must result in a fractional value
		} else if( oteArg->m_oteClass == Pointers.ClassFloat ) {
			double floatA = reinterpret_cast<FloatOte*>( oteArg )->m_location->m_fValue;
			// To avoid generating a second ZeroDivide exception if the first is resumed, we detect and fail on division-by-zero here
			if( floatA != 0 ) {
				double floatR = static_cast<double>( IntegerValueOf( receiver ) );
				FloatOte* oteResult = Float::New( floatR / floatA );
				*( sp - 1 ) = ToOop( oteResult );
				ZeroCountTable::Add( reinterpret_cast<Ote*>( oteResult ) );
				return sp - 1;
			} else
				return Primitive::Failure( _PrimitiveFailureCode::FloatDivideByZero ); // FP divide by zero
		} else
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Unhandled argument type
	} else {
		// We can do this more efficiently in assembler because we can access the overflow flag safely and efficiently
		// However this doesn't matter to much because this code path is used when #perform'ing SmallInteger>>/, or
		// when attempted division was inexact

		SmallInteger r = IntegerValueOf( receiver );
		SmallInteger a = IntegerValueOf( arg );
		// It seems that the VC++ compiler is finally (as of VS2017) able to recognise this sequence as requiring only a single division instruction, so this is better
		// than calling a function written in inline assembler or the CRT DLL ldiv function.
		SmallInteger quot = r / a;
		SmallInteger rem = r % a;

		if( rem == 0 ) {
			StackResult::Signed64( sp - 1, quot );
			return sp - 1;
		}
	}

	return Primitive::Failure( _PrimitiveFailureCode::Unsuccessful ); // Does not divide exactly
}

// Mod implements #\\ for SmallIntegers - it is a remainder with truncation towards negative infinity
// Normally performed in the bytecode loop (InterpreterBytecodeLoop.cpp); should only get here if performed or for failure cases
Oop* IntegerPrimitives::Mod( Oop* const sp, primargcount_t )
{
	Oop receiver = *( sp - 1 );
	Oop arg = *sp;
	if( IsIntegerObject( arg ) ) {
		SmallInteger r = IntegerValueOf( receiver );
		SmallInteger a = IntegerValueOf( arg );
		// It seems that the VC++ compiler is finally (as of VS2017) able to recognise this sequence as requiring only a single division instruction, so this is better
		// than calling a function written in inline assembler or the CRT DLL ldiv function.
		SmallInteger quot = r / a;
		SmallInteger rem = r % a;

		if( quot > 0 || rem == 0 || !( ( a ^ rem ) < 0 ) ) {
			*( sp - 1 ) = IntegerObjectOf( rem );
			return sp - 1;
		} else {
			rem += a;
			*( sp - 1 ) = IntegerObjectOf( rem );
			return sp - 1;
		}

	} else
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Unhandled argument type
}

// This primitive(associated with integer division selector //) does work when
// division is not exact (so this is the same as Divide, but without check
// for exact division). Note that in Smalltalk integer divide truncates towards
// negative infinity, not zero.
//
Oop* IntegerPrimitives::Div( Oop* const sp, primargcount_t )
{
	Oop receiver = *( sp - 1 );
	Oop arg = *sp;
	if( IsIntegerObject( arg ) ) {
		SmallInteger r = IntegerValueOf( receiver );
		SmallInteger a = IntegerValueOf( arg );
		// It seems that the VC++ compiler is finally (as of VS2017) able to recognise this sequence as requiring only a single division instruction
		SmallInteger quo = r / a;
		SmallInteger rem = r % a;

		if( quo > 0 || rem == 0 || !( ( a ^ rem ) < 0 ) ) {
			StackResult::Signed64( sp - 1, quo );
			return sp - 1;
		} else {
			StackResult::Signed64( sp - 1, quo - 1 );
			return sp - 1;
		}
	} else {
		LargeIntegerOte* oteArg = FromOop<LargeIntegerOte*>( arg );
		if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
			SmallInteger r = IntegerValueOf( receiver );
			// Result must be either zero or -1, depending on signs of the operands
			*( sp - 1 ) = r == 0 || ( r ^ oteArg->m_location->Sign( oteArg ) ) >= 0
							  ? ZeroPointer
							  : MinusOnePointer;
			return sp - 1;
		} else {
			// Handling floats here is complicated because we can easily generate a very large integer by dividing by a very small float,
			// so it is better to leave it to the Smalltalk code to handle this case along with any other argument type
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
		}
	}
}

Oop* IntegerPrimitives::Quo( Oop* const sp, primargcount_t )
{
	Oop receiver = *( sp - 1 );
	Oop arg = *sp;
	if( IsIntegerObject( arg ) ) {
		SmallInteger r = IntegerValueOf( receiver );
		SmallInteger a = IntegerValueOf( arg );

		StackResult::Signed64( sp - 1, r / a );
		return sp - 1;
	} else {
		LargeIntegerOte* oteArg = FromOop<LargeIntegerOte*>( arg );
		if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
			// Aside from the one case of `SmallInteger minimum quo: SmallInteger maximum + 1` the result is always zero because
			// every other LargeInteger is larger in magnitude than every other SmallInteger.
			SmallInteger r = IntegerValueOf( receiver );
			*( sp - 1 ) = !( r == MinSmallInteger && IsNegatedMinSmallInteger( oteArg ) )
							  ? ZeroPointer
							  : MinusOnePointer;
			return sp - 1;
		} else {
			// Handling floats here is complicated because we can easily generate a very large integer by dividing by a very small float,
			// so it is better to leave it to the Smalltalk code to handle this case along with any other argument type
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
		}
	}
}

Oop* IntegerPrimitives::PrintString( Oop* const sp, primargcount_t )
{
	Oop integerPointer = *sp;

	// Room for any intptr_t in decimal, with its sign
	char buffer[ 24 ];
	intptr_t value = IntegerValueOf( integerPointer );
	auto [ end, error ] = std::to_chars( buffer, buffer + sizeof( buffer ), value );
	if( error == std::errc() ) {
		auto oteResult = AnsiString::New( buffer, end - buffer );
		*sp = ToOop( oteResult );
		ZeroCountTable::Add( (Ote*) oteResult );
		return sp;
	} else
		return Primitive::Failure( _PrimitiveFailureCode::Failed );
}

Oop* IntegerPrimitives::ByteAt( Oop* const sp, primargcount_t )
{
	Oop oopIndex = *sp;
	if( IsIntegerObject( oopIndex ) ) {
		SmallInteger index = IntegerValueOf( oopIndex );

		SmallInteger value = abs( IntegerValueOf( *( sp - 1 ) ) );
		if( index > 0 && index <= static_cast<SmallInteger>( sizeof( SmallInteger ) ) ) {
			uint8_t byte = ( value >> ( index - 1 ) * 8 ) & 0xff;
			*( sp - 1 ) = IntegerObjectOf( byte );
			return sp - 1;
		} else {
			return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
		}
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

//////////////////////////////////////////////////////////////////////////////
// The comparison and bit operation templates, and their instantiations in the
// primitive table

Oop IntegerPrimitives::BitXor( Oop receiver, Oop arg )
{
	return receiver ^ ( arg - 1 );
}

template <auto Cmp, bool Lt>
Oop* IntegerPrimitives::Compare( Oop* const sp, primargcount_t )
{
	// Normally it is better to jump on the failure case as the static prediction is that forward
	// jumps are not taken, but these primitives are normally only invoked when the special bytecode
	// has triggered the fallback method (unless performed), which suggests the arg will not be a
	// SmallInteger, so the 99% case is that the primitive should fail
	Oop arg = *sp;
	if( !IsIntegerObject( arg ) ) {
		LargeIntegerOte* oteArg = FromOop<LargeIntegerOte*>( arg );
		if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
			// Whether a SmallIntegers is greater than a LargeInteger depends on the sign of the LI
			// - All normalized negative LIs are less than all SmallIntegers
			// - All normalized positive LIs are greater than all SmallIntegers
			// So if sign bit of LI is not set, receiver is < arg
			*( sp - 1 ) = ToOop( ( oteArg->m_location->SignBit( oteArg ) ? Lt : !Lt ) ? Pointers.True : Pointers.False );
			return sp - 1;
		} else
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	} else {
		Oop receiver = *( sp - 1 );
		// We can perform the comparisons without shifting away the SmallInteger bit since it always 1
		*( sp - 1 ) = ToOop( Cmp( static_cast<SmallInteger>( receiver ), static_cast<SmallInteger>( arg ) ) ? Pointers.True : Pointers.False );
		return sp - 1;
	}
}

template <auto Op>
Oop* IntegerPrimitives::BitOp( Oop* const sp, primargcount_t )
{
	Oop arg = *sp;
	if( !IsIntegerObject( arg ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );

	Oop receiver = *( sp - 1 );
	*( sp - 1 ) = Op( receiver, arg );
	return sp - 1;
}

template Oop* IntegerPrimitives::Compare<std::greater_equal<SmallInteger>{}, true>( Oop* const, primargcount_t );
template Oop* IntegerPrimitives::Compare<std::less<SmallInteger>{}, false>( Oop* const, primargcount_t );
template Oop* IntegerPrimitives::Compare<std::greater<SmallInteger>{}, true>( Oop* const, primargcount_t );
template Oop* IntegerPrimitives::Compare<std::less_equal<SmallInteger>{}, false>( Oop* const, primargcount_t );

template Oop* IntegerPrimitives::BitOp<std::bit_and<Oop>{}>( Oop* const, primargcount_t );
template Oop* IntegerPrimitives::BitOp<std::bit_or<Oop>{}>( Oop* const, primargcount_t );
template Oop* IntegerPrimitives::BitOp<IntegerPrimitives::BitXor>( Oop* const, primargcount_t );
