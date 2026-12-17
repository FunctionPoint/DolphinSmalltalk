/******************************************************************************

	File: Utf16StringBuffer.cpp

	Description:

	The implementation of class Utf16StringBuffer (Utf16StringBuffer.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "Utf16StringBuffer.h"

Utf16StringBuffer::Utf16StringBuffer() : m_pBuf( m_wcsBuf ), m_cwch( 0 )
{
}

#pragma warning( suppress : 26495 ) // False positive - the variables are initialized
Utf16StringBuffer::Utf16StringBuffer( UINT cp, LPCCH psz, size_t cch )
{
	FromBytes( cp, psz, cch );
}

Utf16StringBuffer::~Utf16StringBuffer()
{
	if( m_pBuf != m_wcsBuf )
		free( m_pBuf );
}

void Utf16StringBuffer::FromBytes( UINT cp, LPCCH psz, size_t cch )
{
	m_pBuf = cch < std::size( m_wcsBuf ) ? m_wcsBuf : reinterpret_cast<WCHAR*>( malloc( ( cch + 1 ) * sizeof( WCHAR ) ) );

	m_cwch = static_cast<size_t>( ::MultiByteToWideChar( cp, 0, psz, static_cast<int>( cch ), m_pBuf, static_cast<int>( cch ) ) );
	ASSERT( m_cwch <= cch );
	m_pBuf[ m_cwch ] = 0;
}

size_t Utf16StringBuffer::ToUtf8( uint8_t* pDest, size_t cchDest ) const
{
	int cch = ::WideCharToMultiByte( CP_UTF8, 0, m_pBuf, static_cast<int>( m_cwch ), reinterpret_cast<LPSTR>( pDest ), static_cast<int>( cchDest ), nullptr, nullptr );
	ASSERT( cch >= 0 );
	return static_cast<size_t>( cch );
}

Utf16StringBuffer::operator const char16_t*() const
{
	return (char16_t*) m_pBuf;
}

Utf16StringBuffer::operator const wchar_t*() const
{
	return m_pBuf;
}

size_t Utf16StringBuffer::Count() const
{
	return m_cwch;
}
