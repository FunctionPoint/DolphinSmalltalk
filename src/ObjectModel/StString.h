#pragma once

/******************************************************************************

	File: StString.h

	Description:

	VM representation of Smalltalk String class.

	N.B. The representation of this class must NOT be changed.

******************************************************************************/

#include "CharacterMaps.h"
#include "VirtualMachine.h"

#include "StCollection.h"

// Turn off warning about zero length arrays
#pragma warning( disable : 4200 )

namespace St {
class String : public ArrayedCollection
{
public:
};

// Allocates a null-terminated object (ObjectMemory::NewUninitializedNullTermObject). Defined and instantiated
// in ObjectMemoryAllocation.cpp. ByteStringBase calls this rather than ObjectMemory's member because C++20's two-phase lookup
// needs ObjectMemory to be complete where a template names its member, and here it's only declared.
template <class T>
TypedOte<T>* NewUninitializedNullTermObject( size_t byteSize );

template <codepage_t CP, size_t I, class TOte, class TChar>
class ByteStringBase : public ArrayedCollection
{
public:
	typedef TChar CodeUnit;
	static const size_t PointersIndex = I;

	CodeUnit m_characters[ 1 ]; // Variable length array of data

	typedef ByteStringBase<CP, PointersIndex, TOte, TChar> MyType;

	static codepage_t CodePage()
	{
		return CP == CP_ACP ? VirtualMachine::Current().Characters().AnsiCodePage() : CP;
	}

	static TOte* New( size_t cch )
	{
		TOte* stringPointer = reinterpret_cast<TOte*>( NewUninitializedNullTermObject<MyType>( cch ) );
		ASSERT( stringPointer->IsNullTerminated() );
		return stringPointer;
	}

	static TOte* New( LPCCH value, size_t cch )
	{
		TOte* stringPointer = reinterpret_cast<TOte*>( NewUninitializedNullTermObject<MyType>( cch ) );
		MyType* __restrict string = stringPointer->m_location;
		string->m_characters[ cch ] = '\0';
		memcpy( string->m_characters, value, cch );
		ASSERT( stringPointer->IsNullTerminated() );
		return stringPointer;
	}

	static TOte* New( LPCSTR sz )
	{
		size_t cch = strlen( sz );
		TOte* stringPointer = reinterpret_cast<TOte*>( NewUninitializedNullTermObject<MyType>( cch ) );
		MyType* __restrict string = stringPointer->m_location;
		// Copy the string and null terminator
		memcpy( string->m_characters, sz, cch + sizeof( char ) );
		ASSERT( stringPointer->IsNullTerminated() );
		return stringPointer;
	}

	// Allocate a new String from a Unicode string
	static TOte* New( LPCWSTR wsz )
	{
		int cch = ::WideCharToMultiByte( CodePage(), 0, wsz, -1, nullptr, 0, nullptr, nullptr );
		// Length includes null terminator since input is null terminated
		TOte* stringPointer = reinterpret_cast<TOte*>( NewUninitializedNullTermObject<MyType>( ( cch - 1 ) * sizeof( CodeUnit ) ) );
		CodeUnit* psz = stringPointer->m_location->m_characters;
		int cch2 = ::WideCharToMultiByte( CodePage(), 0, wsz, -1, reinterpret_cast<LPSTR>( psz ), cch, nullptr, nullptr );
		UNREFERENCED_PARAMETER( cch2 );
		ASSERT( cch2 == cch );
		ASSERT( stringPointer->IsNullTerminated() );
		return stringPointer;
	}

	static TOte* New( const char16_t* pwch, size_t cwch )
	{
		int cch = ::WideCharToMultiByte( CodePage(), 0, (LPCWCH) pwch, static_cast<int>( cwch ), nullptr, 0, nullptr, nullptr );
		// Length does not include null terminator
		TOte* stringPointer = reinterpret_cast<TOte*>( NewUninitializedNullTermObject<MyType>( cch * sizeof( CodeUnit ) ) );
		CodeUnit* psz = stringPointer->m_location->m_characters;
		psz[ cch ] = '\0';
		int cch2 = ::WideCharToMultiByte( CodePage(), 0, (LPCWCH) pwch, static_cast<int>( cwch ), reinterpret_cast<LPSTR>( psz ), cch, nullptr, nullptr );
		UNREFERENCED_PARAMETER( cch2 );
		ASSERT( cch2 == cch );
		ASSERT( stringPointer->IsNullTerminated() );
		return stringPointer;
	}

	// static TOte* NewLiteral(LPCSTR szValue)
	//{
	//	size_t cch = strlen(szValue);
	//	if (cch > 0)
	//	{
	//		MyOte* oteLiteral = NewWithLen(szValue, cch);
	//		oteLiteral->BeImmutable();
	//		return oteLiteral;
	//	}
	//	else
	//		return Pointers.EmptyString;
	// }
};

// Indexes into the VM's pointer array
const size_t ClassByteString = 84;
const size_t ClassUtf8String = 104;
const size_t ClassUtf16String = 93;

class Utf8String : public ByteStringBase<CP_UTF8, ClassUtf8String, Utf8StringOte, uint8_t>
{
public:
	static Utf8StringOte* NewFromAnsi( const char* pChars, size_t len );

	static Utf8StringOte* NewFromBstr( BSTR bs );
};

class AnsiString : public ByteStringBase<CP_ACP, ClassByteString, AnsiStringOte, char>
{
public:
	static AnsiStringOte* NewFromUtf8( const Utf8String::CodeUnit* pChars, size_t len );
};

class Symbol : public ArrayedCollection // Really a subclass of Utf8String
{
public:
	Utf8String::CodeUnit m_characters[];
};

class Utf16String : public ArrayedCollection // Actually a string subclass
{
public:
	typedef char16_t CodeUnit;
	static const size_t PointersIndex = ClassUtf16String;

	CodeUnit m_characters[];

	static Utf16StringOte* New( LPCWSTR wsz );
	static Utf16StringOte* New( const WCHAR* pChars, size_t len );
	template <codepage_t CP, class T>
	static Utf16StringOte* New( const T* pChars, size_t len );
	static Utf16StringOte* New( Ote* oteByteString );
	static Utf16StringOte* New( size_t cwch );
	static Utf16StringOte* NewFromBstr( BSTR bs );
};

class Utf32String : public ArrayedCollection // Actually a string subclass
{
public:
	typedef char32_t CodeUnit;

	CodeUnit m_characters[];
};
} // namespace St

#define ENCODING_PAIR( e1, e2 ) ( static_cast<int>( e1 ) << 2 | static_cast<int>( e2 ) )
