#pragma once

/******************************************************************************

	File: StCharacter.h

	Description:

	VM representation of Smalltalk Character class.

	N.B. The class here defined is well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StMagnitude.h"
#include "Ote.h"

namespace St {
class Character : public Magnitude
{
public:
	SmallInteger m_code; // Small integer value.
	static constexpr size_t CharacterValueIndex = Magnitude::FixedSize;
	static constexpr size_t FixedSize = CharacterValueIndex + 1;
	static constexpr SmallInteger EncodingMask = 0x3F000000;
	static constexpr SmallInteger Utf16Mask = 0x2000000;
	static constexpr SmallInteger Utf8Mask = 0x1000000;

	static CharOte* NewAnsi( unsigned char value );
	// static CharOte* NewUtf8(char8_t value);
	static CharOte* NewUtf16( char16_t value );
	static CharOte* NewUtf32( char32_t value );

	StringEncoding Encoding() const;
	char32_t CodeUnit() const;
	char32_t CodePoint() const;
	boolean IsUtf8Surrogate() const;
	boolean IsUtf16Surrogate() const;
	boolean IsUtfSurrogate() const;
};
} // namespace St
