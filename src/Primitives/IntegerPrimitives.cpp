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

Oop* IntegerPrimitives::HashMultiply( Oop* const sp, primargcount_t )
{
	Oop arg = *sp;
	if( IsIntegerObject( arg ) ) {
		uint32_t seed = static_cast<uint32_t>( IntegerValueOf( arg ) );
		uint32_t hash = ( seed * 48271 ) & MaxSmallInteger;
		*sp = IntegerObjectOf( hash );
		return sp;
	} else {
		LargeIntegerOte* oteArg = FromOop<LargeIntegerOte*>( arg );
		uint32_t seed = oteArg->m_location->m_digits[ 0 ];
		uint32_t hash = ( seed * 48271 ) & MaxSmallInteger;
		*sp = IntegerObjectOf( hash );
		return sp;
	}
}

//////////////////////////////////////////////////////////////////////////////;
// SmallInteger Bit Manipulation Primitives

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
			// If receiver -ve allMask could be true, depending on comparison with bottom limb
			// If receiver +ve, can never be true
			SmallInteger r = IntegerValueOf( receiver );
			uint32_t* digits = oteArg->m_location->m_digits;
			if( ( r & digits[ 0 ] ) != 0 ) {
				// One or more bits are set in the first limb of the LI and in the SmallInteger
				*( sp - 1 ) = ToOop( Pointers.True );
				return sp - 1;
			} else {
				if( r < 0 ) {
					for( size_t i = oteArg->WordSize() - 1; i > 0; i-- ) {
						if( digits[ i ] != 0 ) {
							*( sp - 1 ) = ToOop( Pointers.True );
							return sp - 1;
						}
					}
				}

				*( sp - 1 ) = ToOop( Pointers.False );
				return sp - 1;
			}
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
			// If receiver -ve allMask could be true, depending on comparison with bottom limb
			// If receiver +ve, can never be true
			SmallInteger r = IntegerValueOf( receiver );
			uint32_t argLow = oteArg->m_location->m_digits[ 0 ];
			*( sp - 1 ) = ToOop( r < 0 && ( ( static_cast<uint32_t>( r ) & argLow ) == argLow ) ? Pointers.True : Pointers.False );
			return sp - 1;
		} else
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Unhandled argument type
	}
}

Oop* IntegerPrimitives::LowBit( Oop* const sp, primargcount_t )
{
	SmallInteger value = *( sp ) ^ 1;
	unsigned long index;
	_BitScanForward( &index, value );
	*sp = IntegerObjectOf( index );
	return sp;
}

Oop* IntegerPrimitives::HighBit( Oop* const sp, primargcount_t )
{
	Oop oopInteger = *sp;
	SmallInteger value = static_cast<SmallInteger>( oopInteger );
	if( value >= 0 ) {
		unsigned long index;
		_BitScanReverse( &index, value );
		*sp = IntegerObjectOf( index );
		return sp;
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::IntegerOutOfRange ); // Negative receiver
	}
}

// BitShift implements #bitShift: for SmallIntegers. The receiver is always a SmallInteger. The primitive fails if
// the argument isn't a SmallInteger, or if a left shift is so large that the result may have more than 64 bits
// (Smalltalk then answers it). A right shift is arithmetic, so negative receivers round towards negative infinity.
Oop* IntegerPrimitives::BitShift( Oop* const sp, primargcount_t )
{
	Oop arg = *sp;
	if( !IsIntegerObject( arg ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );

	SmallInteger value = IntegerValueOf( *( sp - 1 ) );
	SmallInteger shift = IntegerValueOf( arg );
	SmallInteger result;
	if( shift < 0 ) {
		// Shifting right by 31 or more places leaves only the sign
		result = value >> ( shift < -31 ? 31 : -shift );
	} else if( value == 0 ) {
		result = 0;
	} else {
		if( shift > 33 )
			return Primitive::Failure( _PrimitiveFailureCode::IntegerOverflow ); // May not fit in 64 bits
		StackResult::Signed64( sp - 1, static_cast<int64_t>( value ) << shift );
		return sp - 1;
	}
	*( sp - 1 ) = IntegerObjectOf( result );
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
			double floatR = IntegerValueOf( receiver );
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

		SmallInteger r = IntegerValueOf( receiver );
		SmallInteger a = IntegerValueOf( arg );

		StackResult::Signed32( sp - 1, r + a );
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
			double floatR = IntegerValueOf( receiver );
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

		SmallInteger r = IntegerValueOf( receiver );
		SmallInteger a = IntegerValueOf( arg );
		StackResult::Signed32( sp - 1, r - a );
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
			double floatR = IntegerValueOf( receiver );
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
		int64_t result = __emul( r, a );

		Oop oopResult = Integer::NewSigned64( result );
		*( sp - 1 ) = oopResult;
		ZeroCountTable::AddOop( oopResult );
		return sp - 1;
	}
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
			} else if( receiver == IntegerObjectOf( MinSmallInteger ) && oteArg->WordSize() == 1 && oteArg->m_location->m_digits[ 0 ] == ( MinSmallInteger * -1 ) ) {
				*( sp - 1 ) = MinusOnePointer;
				return sp - 1;
			}
			// else any other large integer divisor must result in a fractional value
		} else if( oteArg->m_oteClass == Pointers.ClassFloat ) {
			double floatA = reinterpret_cast<FloatOte*>( oteArg )->m_location->m_fValue;
			// To avoid generating a second ZeroDivide exception if the first is resumed, we detect and fail on division-by-zero here
			if( floatA != 0 ) {
				double floatR = IntegerValueOf( receiver );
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
			StackResult::Signed32( sp - 1, quot );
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
			StackResult::Signed32( sp - 1, quo );
			return sp - 1;
		} else {
			StackResult::Signed32( sp - 1, quo - 1 );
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

		StackResult::Signed32( sp - 1, r / a );
		return sp - 1;
	} else {
		LargeIntegerOte* oteArg = FromOop<LargeIntegerOte*>( arg );
		if( oteArg->m_oteClass == Pointers.ClassLargeInteger ) {
			// Aside from the one case of `SmallInteger minimum quo: SmallInteger maximum + 1` the result is always zero because
			// every other LargeInteger is larger in magnitude than every other SmallInteger.
			SmallInteger r = IntegerValueOf( receiver );
			*( sp - 1 ) = !( r == MinSmallInteger && oteArg->WordSize() == 1 && oteArg->m_location->m_digits[ 0 ] == MaxSmallInteger + 1 )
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
		if( index > 0 && index <= 4 ) {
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
