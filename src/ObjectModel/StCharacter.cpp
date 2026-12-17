/******************************************************************************

	File: StCharacter.cpp

	Description:

	The implementation of class Character (StCharacter.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "ObjectTable.h"
#include "VirtualMachine.h"
#include "StCharacter.h"
#include "StString.h"

using namespace St;

// Characters are not reference counted - very important that param is unsigned in order to calculate offset of
// character object in OTE correctly (otherwise chars > 127 will probably offset off the front of the OTE).
CharOte* Character::NewAnsi( unsigned char value )
{
	CharOte* character = reinterpret_cast<CharOte*>( ObjectTable::At( ObjectTable::FirstCharacterIdx + value ) );
	ASSERT( IntegerValueOf( character->m_location->m_code ) == ( ( static_cast<SmallInteger>( StringEncoding::Ansi ) << 24 ) | value ) );
	return character;
}

CharOte* Character::NewUtf16( char16_t codeUnit )
{
	SmallInteger code;

	// If not a surrogate, may have an ANSI character that can represent the code point
	if( !U_IS_SURROGATE( codeUnit ) ) {
		AnsiString::CodeUnit ansiCodeUnit = 0;
		if( codeUnit == 0 || ( ansiCodeUnit = VirtualMachine::Current().Characters().UnicodeToAnsi( codeUnit ) ) != 0 )
			return NewAnsi( static_cast<unsigned char>( ansiCodeUnit ) );

		// Non-ansi, non-surrogate, so return a full UTF-32 Character
		code = ( static_cast<SmallInteger>( StringEncoding::Utf32 ) << 24 ) | codeUnit;
	} else {
		// Return a UTF-16 Character for surrogates so it is possible to detect surrogates in the image
		code = ( static_cast<SmallInteger>( StringEncoding::Utf16 ) << 24 ) | codeUnit;
	}

	CharOte* character = reinterpret_cast<CharOte*>( ObjectMemory::NewPointerObject( Pointers.ClassCharacter ) );
	character->m_location->m_code = IntegerObjectOf( code );
	character->BeImmutable();

	return character;
}

CharOte* Character::NewUtf32( char32_t value )
{
	if( __isascii( value ) ) {
		return NewAnsi( static_cast<unsigned char>( value ) );
	} else if( U_IS_BMP( value ) ) {
		CHAR ansiCodeUnit = VirtualMachine::Current().Characters().UnicodeToAnsi( value );
		if( ansiCodeUnit != 0 )
			return NewAnsi( static_cast<unsigned char>( ansiCodeUnit ) );
	}

	CharOte* character = reinterpret_cast<CharOte*>( ObjectMemory::NewPointerObject( Pointers.ClassCharacter ) );
	SmallInteger code = ( static_cast<char32_t>( StringEncoding::Utf32 ) << 24 ) | ( value & 0xffffff );
	character->m_location->m_code = IntegerObjectOf( code );
	character->BeImmutable();

	return character;
}

StringEncoding Character::Encoding() const
{
	return static_cast<StringEncoding>( ( m_code >> 25 ) & 0x3 );
}

char32_t Character::CodeUnit() const
{
	return IntegerValueOf( m_code ) & 0xffffff;
}

char32_t Character::CodePoint() const
{
	// For UTF surrogates, this won't actually be a valid code point

	return Encoding() == StringEncoding::Ansi
			   ? VirtualMachine::Current().Characters().AnsiToUnicode( CodeUnit() & 0xff )
			   : CodeUnit();
}

boolean Character::IsUtf8Surrogate() const
{
	return ( IntegerValueOf( m_code ) & ( EncodingMask | 0x80 ) ) == ( Utf8Mask | 0x80 );
}

boolean Character::IsUtf16Surrogate() const
{
	return ( IntegerValueOf( m_code ) & ( EncodingMask | 0xF800 ) ) == ( Utf16Mask | 0xD800 );
}

boolean Character::IsUtfSurrogate() const
{
	return IsUtf8Surrogate() | IsUtf16Surrogate();
}
