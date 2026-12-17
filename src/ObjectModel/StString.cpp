/******************************************************************************

	File: StString.cpp

	Description:

	The implementation of the string classes (StString.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "VirtualMachine.h"
#include "StString.h"
#include "Utf16StringBuffer.h"

using namespace St;

///////////////////////////////////////////////////////////////////////////////
// AnsiString and Utf8String

AnsiStringOte* AnsiString::NewFromUtf8( const Utf8String::CodeUnit* pChars, size_t len )
{
	Utf16StringBuffer utf16( CP_UTF8, (LPCCH) pChars, len );
	return AnsiString::New( utf16, utf16.Count() );
}

Utf8StringOte* Utf8String::NewFromAnsi( const char* pChars, size_t len )
{
	// There is no Windows API for direct conversion from ANSI<->UTF8, so we need to convert to UTF16 first
	Utf16StringBuffer utf16( VirtualMachine::Current().Characters().AnsiCodePage(), pChars, len );
	return Utf8String::New( utf16, utf16.Count() );
}

Utf8StringOte* Utf8String::NewFromBstr( BSTR bs )
{
	return bs == nullptr ? New( "", 0 ) : New( reinterpret_cast<LPCWSTR>( bs ) );
}

///////////////////////////////////////////////////////////////////////////////
// Utf16String

Utf16StringOte* Utf16String::New( size_t cwch )
{
	return reinterpret_cast<Utf16StringOte*>( ObjectMemory::NewUninitializedNullTermObject<Utf16String>( cwch * sizeof( Utf16String::CodeUnit ) ) );
}

Utf16StringOte* Utf16String::New( LPCWSTR value )
{
	size_t cwch = wcslen( value );
	Utf16StringOte* stringPointer = New( cwch );
	Utf16String* __restrict string = stringPointer->m_location;
	memcpy( string->m_characters, value, ( cwch + 1 ) * sizeof( WCHAR ) );
	return stringPointer;
}

Utf16StringOte* Utf16String::New( const WCHAR* value, size_t cwch )
{
	Utf16StringOte* stringPointer = New( cwch );
	Utf16String* string = stringPointer->m_location;
	string->m_characters[ cwch ] = L'\0';
	memcpy( string->m_characters, value, cwch * sizeof( WCHAR ) );
	return stringPointer;
}

template <UINT CP, class T>
Utf16StringOte* Utf16String::New( const T* psz, size_t cch )
{
	// A UTF16 encoded string can never require more code units than a byte encoding (though it will usually require more bytes)
	const UINT cp = CP == CP_ACP ? VirtualMachine::Current().Characters().AnsiCodePage() : CP;
	int cwch = ::MultiByteToWideChar( cp, 0, reinterpret_cast<LPCCH>( psz ), static_cast<int>( cch ), nullptr, 0 );
	Utf16StringOte* stringPointer = New( cwch );
	Utf16String::CodeUnit* pwsz = stringPointer->m_location->m_characters;
	int cwch2 = ::MultiByteToWideChar( cp, 0, reinterpret_cast<LPCCH>( psz ), static_cast<int>( cch ), (LPWSTR) pwsz, cwch );
	pwsz[ cwch ] = L'\0';
	return stringPointer;
}

// A new Utf16String converted from any other kind of string
Utf16StringOte* Utf16String::New( Ote* oteString )
{
	ASSERT( oteString->IsNullTerminated() );

	switch( oteString->m_oteClass->m_location->m_instanceSpec.encoding )

	{
	case StringEncoding::Ansi:
		return Utf16String::New<CP_ACP>( reinterpret_cast<const AnsiStringOte*>( oteString )->m_location->m_characters, oteString->Size() );
	case StringEncoding::Utf8:
		return Utf16String::New<CP_UTF8>( reinterpret_cast<const Utf8StringOte*>( oteString )->m_location->m_characters, oteString->Size() );
	case StringEncoding::Utf16:
		ASSERT( FALSE );
		return reinterpret_cast<Utf16StringOte*>( oteString );
	case StringEncoding::Utf32:
		// TODO: Implement conversion for UTF-32
		return nullptr;
	default:
		__assume( false );
		break;
	}
	return nullptr;
}

Utf16StringOte* Utf16String::NewFromBstr( BSTR bs )
{
	return New( bs, ::SysStringLen( bs ) );
}

// The conversions that the primitives and external calls use
template Utf16StringOte* Utf16String::New<CP_ACP, AnsiString::CodeUnit>( const AnsiString::CodeUnit*, size_t );
template Utf16StringOte* Utf16String::New<CP_UTF8, Utf8String::CodeUnit>( const Utf8String::CodeUnit*, size_t );
