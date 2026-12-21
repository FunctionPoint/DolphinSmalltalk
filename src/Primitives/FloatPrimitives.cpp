/******************************************************************************

	File: FloatPrimitives.cpp

	Description:

	The Float primitives (class FloatPrimitives). These mostly rely directly on
	C runtime library routines.

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "FloatPrimitives.h"
#include "ObjectMemory.h"
#include "VmPointers.h"

// Smalltalk classes
#include "StFloat.h"
#include "StInteger.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <functional>

// Since we are generally flushing back to Smalltalk objects in memory between FP operations, we don't need /Fp:precise
#pragma float_control( precise, off )

using namespace St;

///////////////////////////////////////////////////////////////////////////////
//	Float conversion primitives

Oop* FloatPrimitives::AsFloat( Oop* const sp, primargcount_t )
{
	FloatOte* oteResult = Float::New( static_cast<double>( IntegerValueOf( *sp ) ) );
	*sp = ToOop( oteResult );
	ZeroCountTable::Add( (Ote*) oteResult );
	return sp;
}

Oop* FloatPrimitives::TimesTwoPower( Oop* const sp, primargcount_t )
{
	Oop oopArg = *sp;

	if( IsIntegerObject( oopArg ) ) {
		// Beyond the range of an int the result is infinity or zero anyway
		const int arg = static_cast<int>( std::clamp<int64_t>( IntegerValueOf( oopArg ), INT_MIN, INT_MAX ) );

		FloatOte* oteResult = Float::New();
		FloatOte* oteReceiver = FromOop<FloatOte*>( *( sp - 1 ) );
		// Compiler doesn't have an intrinsic form for ldexp(), and the lib functions uses old x87 instructions
		oteResult->m_location->m_fValue = ldexp( oteReceiver->m_location->m_fValue, arg );
		// exp2(1074) overflows when printing Float.FMin
		// oteResult->m_location->m_fValue = oteReceiver->m_location->m_fValue * exp2(arg);

		*( sp - 1 ) = ToOop( oteResult );
		ZeroCountTable::Add( (Ote*) oteResult );
		return sp - 1;
	} else
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
}

Oop* FloatPrimitives::Exponent( Oop* const sp, primargcount_t )
{
	FloatOte* oteReceiver = FromOop<FloatOte*>( *sp );
	double fValue = oteReceiver->m_location->m_fValue;
	const int exponent = ilogb( fValue );
	// Zero, infinities and NaNs have no exponent. Answer 0 for zero and -1 for
	// the others, as the results of ilogb may not fit in a SmallInteger.
	*sp = exponent == FP_ILOGB0 ? ZeroPointer : exponent == INT_MAX ? MinusOnePointer : IntegerObjectOf( exponent );
	return sp;
}

Oop* FloatPrimitives::Classify( Oop* const sp, primargcount_t )
{
	FloatOte* oteReceiver = FromOop<FloatOte*>( *sp );
	double fValue = oteReceiver->m_location->m_fValue;
	SmallInteger classification = _fpclass( fValue );
	*sp = IntegerObjectOf( classification );
	return sp;
}

///////////////////////////////////////////////////////////////////////////////
// Primitive templates
//
// The primitive table holds the instantiations listed at the end of this
// file. Its entries are only called through the table, so the bodies don't
// need to be visible there.

// The operations. Truncate answers the value itself, as TruncationOp's
// conversion to an integer truncates it.

double FloatPrimitives::Truncate( const double& x )
{
	return x;
}

// The x64 CRT's floor and ceil convert to a 64-bit integer internally, which
// raises an invalid operation exception for values beyond that range when the
// exception is unmasked, as it is by default in Dolphin. A value of 2^52 or
// more (or an infinity or NaN) is already whole, so it's answered as it is.

static constexpr double TwoToThe52 = 4503599627370496.0;

double FloatPrimitives::Floor( const double& x )
{
	return fabs( x ) < TwoToThe52 ? floor( x ) : x;
}

double FloatPrimitives::Ceiling( const double& x )
{
	return fabs( x ) < TwoToThe52 ? ceil( x ) : x;
}

double FloatPrimitives::Atan2( const double& y, const double& x )
{
	return atan2( y, x );
}

double FloatPrimitives::Pow( const double& x, const double& y )
{
	return pow( x, y );
}

double FloatPrimitives::Sin( const double& x )
{
	return sin( x );
}

double FloatPrimitives::Cos( const double& x )
{
	return cos( x );
}

double FloatPrimitives::Tan( const double& x )
{
	return tan( x );
}

double FloatPrimitives::ArcSin( const double& x )
{
	return asin( x );
}

double FloatPrimitives::ArcCos( const double& x )
{
	return acos( x );
}

double FloatPrimitives::ArcTan( const double& x )
{
	return atan( x );
}

double FloatPrimitives::Exp( const double& x )
{
	return exp( x );
}

double FloatPrimitives::Log( const double& x )
{
	return log( x );
}

double FloatPrimitives::Log10( const double& x )
{
	return log10( x );
}

double FloatPrimitives::Sqrt( const double& x )
{
	return sqrt( x );
}

double FloatPrimitives::Abs( const double& x )
{
	return fabs( x );
}

double FloatPrimitives::Negated( const double& x )
{
	return _chgsign( x );
}

double FloatPrimitives::FractionPart( const double& x )
{
	double integerPart;
	return modf( x, &integerPart );
}

double FloatPrimitives::IntegerPart( const double& x )
{
	double integerPart;
	modf( x, &integerPart );
	return integerPart;
}

template <auto Op>
Oop* FloatPrimitives::TruncationOp( Oop* const sp, primargcount_t )
{
	FloatOte* oteFloat = FromOop<FloatOte*>( *sp );
	double fValue = Op( oteFloat->m_location->m_fValue );

	// Every comparison with a NaN is false, so a NaN receiver fails the primitive, as do the infinities. The upper bound is
	// MaxSmallInteger + 1, a power of 2, because MaxSmallInteger itself has no exact double representation.
	constexpr double MinSmallFloat = static_cast<double>( MinSmallInteger );
	if( fValue >= MinSmallFloat && fValue < -MinSmallFloat ) {
		*sp = IntegerObjectOf( static_cast<SmallInteger>( fValue ) );
		return sp;
	}

	// Outside the SmallInteger range, but it may still fit in 64 bits. double( INT64_MIN ) is exactly -2^63, the smallest
	// int64_t, and its negation 2^63 is the nearest double above INT64_MAX, which itself has no double representation.
	constexpr double TwoToThe63 = -double( INT64_MIN );
	if( fValue >= -TwoToThe63 && fValue < TwoToThe63 ) {
		Oop truncated = Integer::NewSigned64( static_cast<int64_t>( fValue ) );
		*sp = truncated;
		ZeroCountTable::AddOop( truncated );
		return sp;
	}

	// Not finite, or needs more than 64 bits: the Smalltalk fallback code handles it
	return Primitive::Failure( _PrimitiveFailureCode::IntegerOverflow );
}

// Compare a number that isn't a NaN with a SmallInteger, which may have no exact
// double representation: answer a negative number, zero or a positive number.
static int CompareWithInteger( double x, SmallInteger value )
{
	const double rounded = static_cast<double>( value );
	if( x != rounded )
		return x < rounded ? -1 : 1;
	// Rounding may have made them equal, so compare the integers. The rounded
	// value is at most 2^62, so it can be converted back.
	const int64_t whole = static_cast<int64_t>( rounded );
	return whole == value ? 0 : whole < value ? -1 : 1;
}

template <auto Pred>
Oop* FloatPrimitives::Compare( Oop* const sp, primargcount_t )
{
	Float* receiver = FromOop<FloatOte*>( *( sp - 1 ) )->m_location;
	// NaN's never compare <, <=, =, >= or > to anything, even another NaN
	if( !receiver->IsNaN() ) {
		Oop oopArg = *sp;
		if( !IsIntegerObject( oopArg ) ) {
			FloatOte* oteArg = FromOop<FloatOte*>( oopArg );
			Float* arg = oteArg->m_location;
			if( oteArg->m_oteClass == Pointers.ClassFloat ) {
				if( !arg->IsNaN() ) {
					*( sp - 1 ) = ToOop( Pred( receiver->m_fValue, arg->m_fValue ) ? Pointers.True : Pointers.False );
					return sp - 1;
				}
			} else {
				// Unhandled arg type, fail into Smalltalk code
				return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
			}
		} else {
			*( sp - 1 ) = ToOop( Pred( CompareWithInteger( receiver->m_fValue, IntegerValueOf( oopArg ) ), 0 ) ? Pointers.True : Pointers.False );
			return sp - 1;
		}
	}

	*( sp - 1 ) = ToOop( Pointers.False );
	return sp - 1;
}

///////////////////////////////////////////////////////////////////////////////
//	Float arithmetic primitives
//
// These are carefully arranged for optimal code generation. In particular the
// Float object to hold the result is allocated before the FP calculation is
// the calculation, although only until the next GC. By allocating the Float upfront,
// the C++ compiler is able to generated code that stores directly from the XMM0
// register into the object. If the Float is allocated after the calculation, then the result value
// will be stored down to a local on the stack, and then copied into the object later, slowing
// down the primitives quite a lot.
// The conditions are also arranged so that the conditional forward jumps are taken in the less
// common case, which reduces branch misprediction overhead.
//
// Division
//
// As specified by ISO 10967, clause 6, a compliant implementation can support a number of 	alternate means for applications to detect FP errors :
//	a) Notification by recording in indicators (see clause 6.2.1).
//	b) Notification by alteration of control flow (see clause 6.2.2).
//	c) Notification by termination with message (see clause 6.2.3).
//
// Here we support (a) and (b) for division by zero, depending on the current FP exception mask. If zero-divide and invalid operation exceptions
// are unmasked, then an FP exception will be raised directly by the division operation below and will interrupt the Smalltalk code causing
// an alteration of control flow (option (b)). If exceptions are masked, then divide by zero will not be raised, and instead a continuation
// value (∞ or -∞) will result. The FP status will correctly reflect division by zero in this case since the actual division operation is
// still performed, which is always required since indicators must always be available, even for option (b) (i.e. only (a), or (a) and (b)
// together, are compliant options.
//

template <auto Op>
Oop* FloatPrimitives::BinaryOp( Oop* const sp, primargcount_t )
{
	Oop oopArg = *sp;
	FloatOte* oteReceiver = FromOop<FloatOte*>( *( sp - 1 ) );
	Float* receiver = oteReceiver->m_location;

	FloatOte* oteResult;
	if( !IsIntegerObject( oopArg ) ) {
		FloatOte* oteArg = FromOop<FloatOte*>( oopArg );
		if( oteArg->m_oteClass == Pointers.ClassFloat ) {
			oteResult = Float::New( Op( receiver->m_fValue, oteArg->m_location->m_fValue ) );
			*( sp - 1 ) = ToOop( oteResult );
			ZeroCountTable::Add( (Ote*) oteResult );
			return sp - 1;
		} else {
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
		}
	} else {
		oteResult = Float::New( Op( receiver->m_fValue, static_cast<double>( IntegerValueOf( oopArg ) ) ) );
		*( sp - 1 ) = ToOop( oteResult );
		ZeroCountTable::Add( (Ote*) oteResult );
		return sp - 1;
	}
}

template <auto Op>
Oop* FloatPrimitives::UnaryOp( Oop* const sp, primargcount_t )
{
	FloatOte* oteReceiver = FromOop<FloatOte*>( *sp );
	Float* receiver = oteReceiver->m_location;

	FloatOte* oteResult = Float::New( Op( receiver->m_fValue ) );

	*sp = ToOop( oteResult );
	ZeroCountTable::Add( (Ote*) oteResult );
	return sp;
}

///////////////////////////////////////////////////////////////////////////////
// The instantiations in the primitive table

template Oop* FloatPrimitives::TruncationOp<FloatPrimitives::Truncate>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::TruncationOp<FloatPrimitives::Floor>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::TruncationOp<FloatPrimitives::Ceiling>( Oop* const, primargcount_t );

template Oop* FloatPrimitives::Compare<std::greater<double>{}>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::Compare<std::greater_equal<double>{}>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::Compare<std::equal_to<double>{}>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::Compare<std::less<double>{}>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::Compare<std::less_equal<double>{}>( Oop* const, primargcount_t );

template Oop* FloatPrimitives::BinaryOp<std::plus<double>{}>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::BinaryOp<std::minus<double>{}>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::BinaryOp<std::multiplies<double>{}>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::BinaryOp<std::divides<double>{}>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::BinaryOp<FloatPrimitives::Atan2>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::BinaryOp<FloatPrimitives::Pow>( Oop* const, primargcount_t );

template Oop* FloatPrimitives::UnaryOp<FloatPrimitives::Sin>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::UnaryOp<FloatPrimitives::Tan>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::UnaryOp<FloatPrimitives::Cos>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::UnaryOp<FloatPrimitives::ArcSin>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::UnaryOp<FloatPrimitives::ArcTan>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::UnaryOp<FloatPrimitives::ArcCos>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::UnaryOp<FloatPrimitives::Log>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::UnaryOp<FloatPrimitives::Exp>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::UnaryOp<FloatPrimitives::Sqrt>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::UnaryOp<FloatPrimitives::Log10>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::UnaryOp<FloatPrimitives::Abs>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::UnaryOp<FloatPrimitives::Negated>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::UnaryOp<FloatPrimitives::FractionPart>( Oop* const, primargcount_t );
template Oop* FloatPrimitives::UnaryOp<FloatPrimitives::IntegerPart>( Oop* const, primargcount_t );
