/******************************************************************************

	File: StFloat.cpp

	Description:

	The implementation of class Float (StFloat.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "Interpreter.h"
#include "OtePools.h"
#include "StFloat.h"

using namespace St;

// IsFinite (StFloat.h)
static_assert( IsFinite( 0.0 ) && IsFinite( -0.0 ) && IsFinite( 1.5 ) && IsFinite( -1.5 ) );
static_assert( IsFinite( ( std::numeric_limits<double>::max )() ) && IsFinite( std::numeric_limits<double>::lowest() ) );
static_assert( IsFinite( std::numeric_limits<double>::denorm_min() ) );
static_assert( !IsFinite( std::numeric_limits<double>::infinity() ) && !IsFinite( -std::numeric_limits<double>::infinity() ) );
static_assert( !IsFinite( std::numeric_limits<double>::quiet_NaN() ) && !IsFinite( -std::numeric_limits<double>::quiet_NaN() ) );

// Allocates a new Float, its value not yet set
FloatOte* Float::New()
{
	ASSERT( sizeof( Float ) == sizeof( double ) + ObjectHeaderSize );

	FloatOte* newFloatPointer = reinterpret_cast<FloatOte*>( OtePools::Floats().NewByteObject( Pointers.ClassFloat, sizeof( double ), Spaces::Floats ) );
	ASSERT( ObjectMemory::HasCurrentMark( newFloatPointer ) );
	ASSERT( newFloatPointer->m_oteClass == Pointers.ClassFloat );
	newFloatPointer->BeImmutable();

	return newFloatPointer;
}

// Allocates and sets the value of a new float
FloatOte* Float::New( double fValue )
{
	ASSERT( sizeof( Float ) == sizeof( double ) + ObjectHeaderSize );

	FloatOte* newFloatPointer = reinterpret_cast<FloatOte*>( OtePools::Floats().NewByteObject( Pointers.ClassFloat, sizeof( double ), Spaces::Floats ) );
	ASSERT( ObjectMemory::HasCurrentMark( newFloatPointer ) );
	ASSERT( newFloatPointer->m_oteClass == Pointers.ClassFloat );
	newFloatPointer->BeImmutable();

	Float* newFloat = newFloatPointer->m_location;
	newFloat->m_fValue = fValue;
	return newFloatPointer;
}
