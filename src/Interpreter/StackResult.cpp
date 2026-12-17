// StackResult.cpp: class StackResult (StackResult.h), which stores the result of
// a primitive or bytecode into a stack slot.

#include "pch.h"
#include "Ist.h"
#include "StackResult.h"
#include "VirtualMachine.h"
#include "StCharacter.h"
#include "StLargeInteger.h"
#include "StString.h"

using namespace St;

void StackResult::SmallValue( Oop* const sp, SmallInteger value )
{
	*sp = IntegerObjectOf( value );
}

void StackResult::Signed32( Oop* const sp, int32_t value )
{
	if( IsIntegerValue( value ) ) {
		*sp = IntegerObjectOf( value );
	} else {
		LargeIntegerOte* oteLi = LargeInteger::NewFromInt32( value );
		*sp = ToOop( oteLi );
		ZeroCountTable::Add( (Ote*) oteLi );
	}
}

void StackResult::Unsigned32( Oop* const sp, uint32_t value )
{
	if( IsPositiveIntegerValue( value ) ) {
		*sp = IntegerObjectOf( value );
	} else {
		LargeIntegerOte* oteLi = LargeInteger::NewFromUint32( value );
		*sp = ToOop( oteLi );
		ZeroCountTable::Add( (Ote*) oteLi );
	}
}

void StackResult::IntPtr( Oop* const sp, intptr_t value )
{
	if( IsIntegerValue( value ) ) {
		*sp = IntegerObjectOf( value );
	} else
		Signed64( sp, value );
}

void StackResult::UIntPtr( Oop* const sp, uintptr_t value )
{
	if( IsPositiveIntegerValue( value ) ) {
		*sp = IntegerObjectOf( value );
	} else
		Unsigned64( sp, value );
}

void StackResult::Unsigned64( Oop* const sp, uint64_t value )
{
	Oop result = LargeInteger::NewUnsigned64( value );
	*sp = result;
	ZeroCountTable::AddOop( result );
}

void StackResult::Signed64( Oop* const sp, int64_t value )
{
	Oop result = LargeInteger::NewSigned64( value );
	*sp = result;
	ZeroCountTable::AddOop( result );
}

void StackResult::CodePoint( Oop* const sp, char32_t codePoint )
{
	ASSERT( U_IS_UNICODE_CHAR( codePoint ) );

	// Try to use one of the fixed set of ANSI chars if we can
	if( __isascii( codePoint ) ) {
		CharOte* oteResult = Character::NewAnsi( static_cast<AnsiString::CodeUnit>( codePoint ) );
		*sp = ToOop( oteResult );
		return;
	} else if( U_IS_BMP( codePoint ) ) {
		CHAR ansi = VirtualMachine::Current().Characters().UnicodeToAnsi( codePoint );
		if( ansi != 0 ) {
			CharOte* oteResult = Character::NewAnsi( ansi );
			*sp = ToOop( oteResult );
			return;
		}
	}

	// Otherwise represent as new Character with a Utf32 encoding (i.e. as the Unicode code point)
	CharOte* character = reinterpret_cast<CharOte*>( ObjectMemory::NewPointerObject( Pointers.ClassCharacter ) );
	SmallInteger code = ( static_cast<SmallInteger>( StringEncoding::Utf32 ) << 24 ) | codePoint;
	character->m_location->m_code = IntegerObjectOf( code );
	character->BeImmutable();
	*sp = ToOop( character );
	ZeroCountTable::Add( (Ote*) character );
}
