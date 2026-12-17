#pragma once

// CharacterMaps.h: the ANSI code page the VM's strings use, and the tables that map its code units to and from UTF-16
// (CharacterMaps.cpp). Set up once when the VM starts, from the system's ANSI code page (or Windows 1252, if that isn't
// a single-byte code page). Part of VirtualMachine, which owns it
// (VirtualMachine::Current().Characters()).

typedef UINT codepage_t;

class CharacterMaps
{
public:
	CharacterMaps() = default;
	CharacterMaps( const CharacterMaps& ) = delete;
	CharacterMaps& operator=( const CharacterMaps& ) = delete;

	// Set up the code page and the tables, and publish the code page and the replacement character to the image (the
	// data exports AnsiCodePage and UnicodeDefaultChar, ImageExports.h). Answers false if there isn't enough memory.
	bool Initialize();

	// The ANSI code page of AnsiStrings
	codepage_t AnsiCodePage() const;

	// The character that replaces a Unicode character with no ANSI equivalent, and the one that replaces invalid UTF
	// input
	char AnsiReplacementChar() const;
	char16_t UnicodeReplacementChar() const;

	// The UTF-16 code unit of an ANSI code unit (only its low byte is used, so a signed char works too)
	char16_t AnsiToUnicode( unsigned ansiCodeUnit ) const;

	// The ANSI code unit of a UTF-16 code unit (or a code point in the Basic Multilingual Plane), or 0 if it has none
	char UnicodeToAnsi( char32_t codeUnit ) const;

private:
	codepage_t m_ansiCodePage = 0;
	wchar_t m_unicodeReplacementChar = 0;
	char m_ansiReplacementChar = 0;
	wchar_t m_ansiToUnicode[ 256 ];
	char m_unicodeToAnsi[ 65536 ];
};
