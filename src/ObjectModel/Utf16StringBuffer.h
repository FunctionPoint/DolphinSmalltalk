#pragma once

// Utf16StringBuffer.h: a null-terminated UTF-16 copy of a string in another code
// page, for calling Windows functions and for output (Utf16StringBuffer.cpp). A
// short string is held in the object itself, a longer one on the C heap.

class Utf16StringBuffer
{
public:
	Utf16StringBuffer();
	Utf16StringBuffer( const Utf16StringBuffer& ) = delete;
	Utf16StringBuffer( const Utf16StringBuffer&& ) = delete;
	Utf16StringBuffer( UINT cp, LPCCH psz, size_t cch );
	~Utf16StringBuffer();

	void FromBytes( UINT cp, LPCCH psz, size_t cch );
	size_t ToUtf8( uint8_t* pDest = nullptr, size_t cchDest = 0 ) const;

	operator const char16_t*() const;
	operator const wchar_t*() const;
	size_t Count() const;

private:
	WCHAR* m_pBuf;
	size_t m_cwch;
	WCHAR m_wcsBuf[ 256 - sizeof( void* ) - sizeof( size_t ) ];
};
