// CharacterMaps.cpp: the ANSI code page and its maps to and from UTF-16 (CharacterMaps.h)

#include "pch.h"
#include "Ist.h"

#include "RcVm.h"
#include "CharacterMaps.h"
#include "ImageExports.h"

bool CharacterMaps::Initialize()
{
	char byteCharSet[ 256 ];
	for( auto i = 0u; i < 256; i++ )
		byteCharSet[ i ] = static_cast<char>( i );

	CPINFOEX cpInfo;
	::GetCPInfoExW( ::GetACP(), 0, &cpInfo );

	// First check some assumptions about the code page
	// 1. We expect code page to have a maximum character size of 1.
	// 2. Empirical evidence is that none of the standard code pages will map any of the ansi code units to more
	// than one UTF16 code unit.
	// If either assumption is not true, the implementation will not work correctly, so we switch to Windows 1252
	if( cpInfo.MaxCharSize != 1 || ::MultiByteToWideChar( cpInfo.CodePage, 0, byteCharSet, 256, nullptr, 0 ) > 256 ) {
		TraceFormatted( IDP_UNSUPPORTED_ACP, cpInfo.CodePage );
		::GetCPInfoExW( 1252, 0, &cpInfo );
	}

	m_ansiCodePage = cpInfo.CodePage;
	m_ansiReplacementChar = cpInfo.DefaultChar[ 0 ];

	::GetCPInfoExW( CP_UTF8, 0, &cpInfo );
	m_unicodeReplacementChar = cpInfo.UnicodeDefaultChar;

	// Publish them to the image
	::AnsiCodePage = m_ansiCodePage;
	::UnicodeDefaultChar = m_unicodeReplacementChar;

	// Map the ansi code units to unicode code points using the current code page.
	::MultiByteToWideChar( m_ansiCodePage, MB_PRECOMPOSED, byteCharSet, 256, m_ansiToUnicode, 256 );

	// Create the reverse map - it will be very sparse, but as it only consumes 64Kb it isn't worth using a hash table
	memset( m_unicodeToAnsi, 0, sizeof( m_unicodeToAnsi ) );
	wchar_t* wideChars = reinterpret_cast<wchar_t*>( _malloca( 65536 * sizeof( wchar_t ) ) );
	if( wideChars == nullptr )
		return false;

	auto i = 0u;
	for( ; i < 0xd800; i++ )
		wideChars[ i ] = static_cast<wchar_t>( i );
	for( ; i <= 0xdfff; i++ )
		wideChars[ i ] = 0;
	for( ; i <= 0xffff; i++ )
		wideChars[ i ] = static_cast<wchar_t>( i );

	VERIFY( ::WideCharToMultiByte( m_ansiCodePage, WC_NO_BEST_FIT_CHARS, wideChars, 65536, m_unicodeToAnsi, 65536, "\0", nullptr ) == 65536 );
	_freea( wideChars );

	return true;
}

///////////////////////////////////////////////////////////////////////////////
// Properties

codepage_t CharacterMaps::AnsiCodePage() const
{
	return m_ansiCodePage;
}

char CharacterMaps::AnsiReplacementChar() const
{
	return m_ansiReplacementChar;
}

char16_t CharacterMaps::UnicodeReplacementChar() const
{
	return m_unicodeReplacementChar;
}

char16_t CharacterMaps::AnsiToUnicode( unsigned ansiCodeUnit ) const
{
	return m_ansiToUnicode[ ansiCodeUnit & 0xff ];
}

char CharacterMaps::UnicodeToAnsi( char32_t codeUnit ) const
{
	ASSERT( codeUnit <= 0xffff );
	return m_unicodeToAnsi[ codeUnit ];
}
