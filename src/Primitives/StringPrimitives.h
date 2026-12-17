#pragma once

// StringPrimitives.h: the String primitives (StringPrimitives.cpp). The
// receiver is a string of any encoding (ANSI, UTF-8, UTF-16 or UTF-32);
// string arguments may be of any encoding too.

#include "Primitive.h"

class StringPrimitives
{
public:
	// #at: and #at:put:
	static Oop* At( Oop* const sp, const primargcount_t argCount );
	static Oop* AtPut( Oop* const sp, primargcount_t argCount );

	// #nextIdentityIndexOf:from:to:
	static Oop* NextIndexOfFromTo( Oop* const sp, primargcount_t argCount );

	// #trueCompare:, #_collate: and #_cmp:, answering a negative number, zero or
	// a positive number as the receiver is less than, equal to or greater than
	// the argument; and #=
	template <auto OpA, auto OpW>
	static Oop* Compare( Oop* const sp, primargcount_t argCount );
	static Oop* Equal( Oop* const sp, primargcount_t argCount );

	// #,: the result has the receiver's encoding, except that ANSI with UTF-8
	// gives UTF-8, and ANSI with UTF-16 gives UTF-16
	static Oop* Concatenate( Oop* const sp, primargcount_t argCount );

	// #asAnsiString, #asUtf8String, #asUtf16String and #asUtf32String
	static Oop* AsAnsiString( Oop* const sp, primargcount_t argCount );
	static Oop* AsUtf8String( Oop* const sp, primargcount_t argCount );
	static Oop* AsUtf16String( Oop* const sp, primargcount_t argCount );
	static Oop* AsUtf32String( Oop* const sp, primargcount_t argCount );

	// The comparisons that Compare applies, named in the primitive table: the
	// current user's locale (Cmp), the same ignoring case (CmpI), and code unit
	// by code unit (CmpOrdinal), for ANSI strings (A) and UTF-16 (W). They
	// answer a negative number, zero or a positive number.
	static int CmpA( const char* psz1, size_t cch1, const char* psz2, size_t cch2 );
	static int CmpW( const char16_t* psz1, size_t cch1, const char16_t* psz2, size_t cch2 );
	static int CmpIgnoreCaseA( const char* psz1, size_t cch1, const char* psz2, size_t cch2 );
	static int CmpIgnoreCaseW( const char16_t* psz1, size_t cch1, const char16_t* psz2, size_t cch2 );
	static int CmpOrdinalA( const char* psz1, size_t cch1, const char* psz2, size_t cch2 );
	static int CmpOrdinalW( const char16_t* psz1, size_t cch1, const char16_t* psz2, size_t cch2 );
};
