/******************************************************************************

	File: StringPrimitives.cpp

	Description:

	The String primitives (class StringPrimitives).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "VirtualMachine.h"
#include "StringPrimitives.h"

// Smalltalk classes
#include "StBehavior.h"
#include "StString.h"
#include "StCharacter.h"
#include "Utf16StringBuffer.h"

using namespace St;

#pragma comment( lib, "icuuc.lib" )

///////////////////////////////////////////////////////////////////////////////
// String comparisons
//
// The comparisons answer a negative number, zero or a positive number. The
// ...A versions compare ANSI (or UTF-8) code units, the ...W versions UTF-16.

int StringPrimitives::CmpIgnoreCaseA( const char* psz1, size_t cch1, const char* psz2, size_t cch2 )
{
	return ::CompareStringA( LOCALE_USER_DEFAULT, NORM_IGNORECASE | LOCALE_USE_CP_ACP, psz1, static_cast<int>( cch1 ), psz2, static_cast<int>( cch2 ) ) - 2;
}

int StringPrimitives::CmpIgnoreCaseW( const char16_t* psz1, size_t cch1, const char16_t* psz2, size_t cch2 )
{
	return ::CompareStringW( LOCALE_USER_DEFAULT, NORM_IGNORECASE, (PCNZWCH) psz1, static_cast<int>( cch1 ), (PCNZWCH) psz2, static_cast<int>( cch2 ) ) - 2;
}

int StringPrimitives::CmpA( const char* psz1, size_t cch1, const char* psz2, size_t cch2 )
{
	// lstrcmpA will stop at the first embedded null, and although our strings have a null
	// terminator, they can also contain embedded nulls, and whole string should be compared.
	// lstrcmpA is just a wrapper around CompareStringA. It passes the same values for locale and flags.
	return CompareStringA( LOCALE_USER_DEFAULT, LOCALE_USE_CP_ACP, psz1, static_cast<int>( cch1 ), psz2, static_cast<int>( cch2 ) ) - 2;
}

int StringPrimitives::CmpW( const char16_t* psz1, size_t cch1, const char16_t* psz2, size_t cch2 )
{
	// lstrcmpW is just a wrapper around CompareStringA. It passes the same values for locale and flags.
	return CompareStringW( LOCALE_USER_DEFAULT, 0, (PCNZWCH) psz1, static_cast<int>( cch1 ), (PCNZWCH) psz2, static_cast<int>( cch2 ) ) - 2;
}

int StringPrimitives::CmpOrdinalA( const char* psz1, size_t cch1, const char* psz2, size_t cch2 )
{
	int cmp = memcmp( psz1, psz2, min( cch1, cch2 ) );
	return cmp == 0 && cch1 != cch2
			   ? cch1 < cch2 ? -1 : 1
			   : cmp;
}

int StringPrimitives::CmpOrdinalW( const char16_t* psz1, size_t cch1, const char16_t* psz2, size_t cch2 )
{
	return CompareStringOrdinal( (LPCWCH) psz1, static_cast<int>( cch1 ), (LPCWCH) psz2, static_cast<int>( cch2 ), FALSE ) - 2;
}

namespace {
// The comparisons for equality, which Equal applies
bool EqualA( const char* psz1, size_t cch1, const char* psz2, size_t cch2 )
{
	return cch1 == cch2 && memcmp( psz1, psz2, cch1 ) == 0;
}

bool EqualW( const char16_t* psz1, size_t cch1, const char16_t* psz2, size_t cch2 )
{
	return cch1 == cch2 && CompareStringOrdinal( (LPCWCH) psz1, static_cast<int>( cch1 ), (LPCWCH) psz2, static_cast<int>( cch2 ), FALSE ) == CSTR_EQUAL;
}
} // namespace

// Compare two strings of any encodings, converting them to UTF-16 unless both
// are ANSI (or, with Utf8OpA, both UTF-8)
template <typename T, auto OpA, auto OpW, bool Utf8OpA = false>
static T AnyStringCompare( const Ote* oteReceiver, const Ote* oteArg )
{
	switch( ENCODING_PAIR( oteReceiver->m_oteClass->m_location->m_instanceSpec.encoding, oteArg->m_oteClass->m_location->m_instanceSpec.encoding ) ) {
	case ENCODING_PAIR( StringEncoding::Ansi, StringEncoding::Ansi ):
		// This is the one case where we can use an Ansi comparison. It can't be used for CP_UTF8.
		return OpA(
			reinterpret_cast<const AnsiStringOte*>( oteReceiver )->m_location->m_characters,
			oteReceiver->Size(),
			reinterpret_cast<const AnsiStringOte*>( oteArg )->m_location->m_characters,
			oteArg->Size() );

	case ENCODING_PAIR( StringEncoding::Ansi, StringEncoding::Utf8 ): {
		Utf16StringBuffer receiverW( VirtualMachine::Current().Characters().AnsiCodePage(), reinterpret_cast<const AnsiStringOte*>( oteReceiver )->m_location->m_characters, oteReceiver->Size() );
		Utf16StringBuffer argW( CP_UTF8, ( LPCCH ) reinterpret_cast<const Utf8StringOte*>( oteArg )->m_location->m_characters, oteArg->Size() );
		return OpW( receiverW, receiverW.Count(), argW, argW.Count() );
	}

	case ENCODING_PAIR( StringEncoding::Ansi, StringEncoding::Utf16 ): {
		Utf16StringBuffer receiverW( VirtualMachine::Current().Characters().AnsiCodePage(), reinterpret_cast<const AnsiStringOte*>( oteReceiver )->m_location->m_characters, oteReceiver->Size() );
		return OpW(
			receiverW,
			receiverW.Count(),
			reinterpret_cast<const Utf16StringOte*>( oteArg )->m_location->m_characters,
			oteArg->Size() / sizeof( Utf16String::CodeUnit ) );
	}

	case ENCODING_PAIR( StringEncoding::Utf8, StringEncoding::Ansi ): {
		Utf16StringBuffer receiverW( CP_UTF8, ( LPCCH ) reinterpret_cast<const Utf8StringOte*>( oteReceiver )->m_location->m_characters, oteReceiver->Size() );
		Utf16StringBuffer argW( VirtualMachine::Current().Characters().AnsiCodePage(), reinterpret_cast<const AnsiStringOte*>( oteArg )->m_location->m_characters, oteArg->Size() );
		return OpW( receiverW, receiverW.Count(), argW, argW.Count() );
	}

	case ENCODING_PAIR( StringEncoding::Utf8, StringEncoding::Utf8 ): {
		if( Utf8OpA ) {
			return OpA(
				reinterpret_cast<LPCSTR>( reinterpret_cast<const Utf8StringOte*>( oteReceiver )->m_location->m_characters ),
				oteReceiver->Size(),
				reinterpret_cast<LPCSTR>( reinterpret_cast<const Utf8StringOte*>( oteArg )->m_location->m_characters ),
				oteArg->Size() );
		} else {
			Utf16StringBuffer receiverW( CP_UTF8, ( LPCCH ) reinterpret_cast<const Utf8StringOte*>( oteReceiver )->m_location->m_characters, oteReceiver->Size() );
			Utf16StringBuffer argW( CP_UTF8, ( LPCCH ) reinterpret_cast<const Utf8StringOte*>( oteArg )->m_location->m_characters, oteArg->Size() );
			return OpW( receiverW, receiverW.Count(), argW, argW.Count() );
		}
	}

	case ENCODING_PAIR( StringEncoding::Utf8, StringEncoding::Utf16 ): {
		Utf16StringBuffer receiverW( CP_UTF8, ( LPCCH ) reinterpret_cast<const Utf8StringOte*>( oteReceiver )->m_location->m_characters, oteReceiver->Size() );
		return OpW(
			receiverW,
			receiverW.Count(),
			reinterpret_cast<const Utf16StringOte*>( oteArg )->m_location->m_characters,
			oteArg->Size() / sizeof( Utf16String::CodeUnit ) );
	}

	case ENCODING_PAIR( StringEncoding::Utf16, StringEncoding::Ansi ): {
		Utf16StringBuffer argW( VirtualMachine::Current().Characters().AnsiCodePage(), reinterpret_cast<const AnsiStringOte*>( oteArg )->m_location->m_characters, oteArg->Size() );
		return OpW(
			reinterpret_cast<const Utf16StringOte*>( oteReceiver )->m_location->m_characters,
			oteReceiver->Size() / sizeof( Utf16String::CodeUnit ),
			argW,
			argW.Count() );
	}

	case ENCODING_PAIR( StringEncoding::Utf16, StringEncoding::Utf8 ): {
		Utf16StringBuffer argW( CP_UTF8, ( LPCCH ) reinterpret_cast<const Utf8StringOte*>( oteArg )->m_location->m_characters, oteArg->Size() );
		return OpW( reinterpret_cast<const Utf16StringOte*>( oteReceiver )->m_location->m_characters, oteReceiver->Size() / sizeof( Utf16String::CodeUnit ), argW, argW.Count() );
	}

	case ENCODING_PAIR( StringEncoding::Utf16, StringEncoding::Utf16 ): {
		return OpW(
			reinterpret_cast<const Utf16StringOte*>( oteReceiver )->m_location->m_characters, oteReceiver->Size() / sizeof( Utf16String::CodeUnit ),
			reinterpret_cast<const Utf16StringOte*>( oteArg )->m_location->m_characters, oteArg->Size() / sizeof( Utf16String::CodeUnit ) );
	}
	default:
		return OpA(
			reinterpret_cast<const AnsiStringOte*>( oteReceiver )->m_location->m_characters,
			oteReceiver->Size(),
			reinterpret_cast<const AnsiStringOte*>( oteArg )->m_location->m_characters,
			oteArg->Size() );
	}
}

// ICU is known to fire the RTCC smaller type assignment check, e.g. from U8_NEXT. It is a false positive.
#pragma runtime_checks( "c", off )

// Locate the next occurrence of the given character in the receiver between the specified indices.
Oop* StringPrimitives::NextIndexOfFromTo( Oop* const sp, primargcount_t )
{
	Oop integerPointer = *sp;
	if( IsIntegerObject( integerPointer ) ) {
		const SmallInteger to = IntegerValueOf( integerPointer );

		integerPointer = *( sp - 1 );
		if( IsIntegerObject( integerPointer ) ) {
			const SmallInteger from = IntegerValueOf( integerPointer );

			Oop valuePointer = *( sp - 2 );

			Oop answer = ZeroPointer;
			// If not a character, or the search interval is empty, we treat as not found
			if( ( ObjectMemory::FetchClassOf( valuePointer ) == Pointers.ClassCharacter ) ) {
				CharOte* oteChar = FromOop<CharOte*>( valuePointer );
				Character* charObj = oteChar->m_location;
				if( to >= from ) {
					StringOte* oteReceiver = FromOop<StringOte*>( *( sp - 3 ) );
					ASSERT( !oteReceiver->IsPointers() );

					switch( oteReceiver->m_oteClass->m_location->m_instanceSpec.encoding ) {
					case StringEncoding::Ansi: {
						AnsiStringOte* oteAnsi = reinterpret_cast<AnsiStringOte*>( oteReceiver );
						const auto length = oteAnsi->SizeForRead();
						// We can only be in here if to>=from, so if to>=1, then => from >= 1
						// furthermore if to <= length then => from <= length
						if( from >= 1 && static_cast<size_t>( to ) <= length ) {
							// Search is in bounds, lets do it
							Oop answer = ZeroPointer;
							// If not a byte char, can't possibly be in a byte string (treat as not found, rather than primitive failure)
							if( charObj->Encoding() == StringEncoding::Ansi ) {
								const AnsiString::CodeUnit charValue = static_cast<AnsiString::CodeUnit>( charObj->CodeUnit() );

								AnsiString* chars = oteAnsi->m_location;

								auto i = from - 1;
								while( i < to ) {
									if( chars->m_characters[ i++ ] == charValue ) {
										*( sp - 3 ) = IntegerObjectOf( i );
										return sp - 3;
									}
								}
							}

							// Not found, drop through and return zero
						} else {
							// To/from out of bounds
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
						}
					} break;

					case StringEncoding::Utf8: {
						auto oteUtf = reinterpret_cast<Utf8StringOte*>( oteReceiver );
						const auto length = oteUtf->SizeForRead();
						// We can only be in here if to>=from, so if to>=1, then => from >= 1
						// furthermore if to <= length then => from <= length
						// It is OK for from to point to a trail surrogate
						if( from >= 1 && static_cast<size_t>( to ) <= length ) {
							// Search is in bounds, lets do it

							if( __isascii( charObj->CodeUnit() ) || charObj->IsUtf8Surrogate() ) {
								// Can perform a fast byte search

								uint8_t codeUnit = charObj->CodeUnit() & 0xFF;
								auto s = oteUtf->m_location->m_characters;
								auto i = from - 1;
								while( i < to ) {
									if( s[ i++ ] == codeUnit ) {
										*( sp - 3 ) = IntegerObjectOf( i );
										return sp - 3;
									}
								}
							} else if( !charObj->IsUtf16Surrogate() ) {
								// Slower search for a non-byte character

								const auto codePoint = charObj->CodePoint();
								const auto s = oteUtf->m_location->m_characters;
								auto i = from - 1;
								while( i < to ) {
									char32_t c;
									auto next = i;

									U8_NEXT( s, next, to, c );

									if( c == codePoint ) {
										*( sp - 3 ) = IntegerObjectOf( i + 1 );
										return sp - 3;
									}
									i = next;
								}
							}

							// Not found or a UTF-16 surrogate. Drop through and return zero
						} else {
							// To/from out of bounds
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
						}
					} break;

					case StringEncoding::Utf16: {
						auto oteUtf = reinterpret_cast<Utf16StringOte*>( oteReceiver );
						const auto length = oteUtf->SizeForRead();
						// We can only be in here if to>=from, so if to>=1, then => from >= 1
						// furthermore if to <= length then => from <= length
						// It is OK for from to point to a trail surrogate
						if( from >= 1 && static_cast<size_t>( to ) <= length ) {
							// Search is in bounds, lets do it

							if( !charObj->IsUtfSurrogate() ) {
								auto codePoint = charObj->CodePoint();
								auto s = oteUtf->m_location->m_characters;
								auto i = from - 1;
								while( i < to ) {
									char32_t c;
									size_t next = i;
									U16_NEXT_UNSAFE( s, next, c );
									if( c == codePoint ) {
										*( sp - 3 ) = IntegerObjectOf( i + 1 );
										return sp - 3;
									}
									i = static_cast<decltype( i )>( next );
								}

								// Not found. Drop through and return zero
							} else {
								if( charObj->IsUtf16Surrogate() ) {
									char16_t codeUnit = charObj->CodeUnit() & 0xFFFF;
									auto s = oteUtf->m_location->m_characters;
									auto i = from - 1;
									while( i < to ) {
										if( s[ i++ ] == codeUnit ) {
											*( sp - 3 ) = IntegerObjectOf( i );
											return sp - 3;
										}
									}
								} else {
									// A UTF-16 string can contain a UTF-16 surrogate, but not a UTF-8 surrogate
								}

								// Not found. Drop through and return zero
							}
						} else {
							// To/from out of bounds
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
						}
					} break;

					case StringEncoding::Utf32: {
						auto oteUtf = reinterpret_cast<Utf32StringOte*>( oteReceiver );
						const auto length = oteUtf->SizeForRead();
						// We can only be in here if to>=from, so if to>=1, then => from >= 1
						// furthermore if to <= length then => from <= length
						if( from >= 1 && static_cast<size_t>( to ) <= length ) {
							// Search is in bounds, lets do it
							auto codePoint = charObj->CodePoint();
							auto s = oteUtf->m_location->m_characters;
							auto i = from - 1;
							while( i < to ) {
								if( s[ i++ ] == codePoint ) {
									*( sp - 3 ) = IntegerObjectOf( i );
									return sp - 3;
								}
							}

							// Not found, drop through and return 0
						} else {
							// To/from out of bounds
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
						}
					} break;

					default:
						// Unrecognised encoding
						__assume( false );
						return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
					}
				}
			}

			// Not a Character, or a surrogate Character of different encoding, or empty search interval
			*( sp - 3 ) = ZeroPointer;
			return sp - 3;
		} else {
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 ); // from not an integer
		}
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter3 ); // to not an integer
	}
}
#pragma runtime_checks( "c", restore )

Oop* StringPrimitives::At( Oop* const sp, const primargcount_t argCount )
{
	Oop* newSp = sp - argCount;
	const Oop oopIndex = *( newSp + 1 );
	if( IsIntegerObject( oopIndex ) ) {
		SmallInteger index = IntegerValueOf( oopIndex ) - 1;
		AnsiStringOte* oteReceiver = FromOop<AnsiStringOte*>( *newSp );
		switch( oteReceiver->m_oteClass->m_location->m_instanceSpec.encoding ) {
		case StringEncoding::Ansi:
			if( static_cast<size_t>( index ) < oteReceiver->BytesSize() ) {
				AnsiString::CodeUnit codeUnit = oteReceiver->m_location->m_characters[ index ];
				*newSp = ToOop( Character::NewAnsi( codeUnit ) );
				return newSp;
			}
			break;

		case StringEncoding::Utf8: {
			if( static_cast<size_t>( index ) < oteReceiver->BytesSize() ) {
				Utf8String::CodeUnit codeUnit = reinterpret_cast<Utf8String*>( oteReceiver->m_location )->m_characters[ index ];

				// Will push an ANSI encoded Character if we can, else a Utf8 surrogate.
				// We also "fallback" to interpret the content as ANSI if the character is non-ASCII but not a valid UTF-8 surrogate
				if( U8_IS_SINGLE( codeUnit ) ) {
					CharOte* oteResult = Character::NewAnsi( static_cast<AnsiString::CodeUnit>( codeUnit ) );
					*newSp = ToOop( oteResult );
				} else {
					// Otherwise return a UTF-8 surrogate Character
					CharOte* character = reinterpret_cast<CharOte*>( ObjectMemory::NewPointerObject( Pointers.ClassCharacter ) );
					SmallInteger code = ( static_cast<SmallInteger>( StringEncoding::Utf8 ) << 24 ) | codeUnit;
					character->m_location->m_code = IntegerObjectOf( code );
					character->BeImmutable();
					*newSp = ToOop( character );
					ZeroCountTable::Add( (Ote*) character );
				}
				return newSp;
			}
			break;
		}

		case StringEncoding::Utf16: {
			if( static_cast<size_t>( index ) < ( oteReceiver->BytesSize() / sizeof( Utf16String::CodeUnit ) ) ) {
				Utf16String::CodeUnit codeUnit = reinterpret_cast<Utf16String*>( oteReceiver->m_location )->m_characters[ index ];
				SmallInteger code;

				// If not a surrogate, may have an ANSI character that can represent the code point
				if( !U_IS_SURROGATE( codeUnit ) ) {
					AnsiString::CodeUnit ansiCodeUnit = 0;
					if( codeUnit == 0 || ( ansiCodeUnit = VirtualMachine::Current().Characters().UnicodeToAnsi( codeUnit ) ) != 0 ) {
						CharOte* oteResult = Character::NewAnsi( static_cast<unsigned char>( ansiCodeUnit ) );
						*newSp = ToOop( oteResult );
						return newSp;
					}

					// Non-ansi, non-surrogate, so return a full UTF-32 Character
					code = ( static_cast<SmallInteger>( StringEncoding::Utf32 ) << 24 ) | codeUnit;
				} else {
					// Return a UTF-16 Character for surrogates so it is possible to detect surrogates in the image
					code = ( static_cast<SmallInteger>( StringEncoding::Utf16 ) << 24 ) | codeUnit;
				}

				CharOte* character = reinterpret_cast<CharOte*>( ObjectMemory::NewPointerObject( Pointers.ClassCharacter ) );
				character->m_location->m_code = IntegerObjectOf( code );
				character->BeImmutable();
				*newSp = ToOop( character );
				ZeroCountTable::Add( (Ote*) character );

				return newSp;
			}
			break;
		}

		case StringEncoding::Utf32: {
			if( static_cast<size_t>( index ) < ( oteReceiver->BytesSize() / sizeof( Utf32String::CodeUnit ) ) ) {
				Utf32String::CodeUnit codePoint = reinterpret_cast<Utf32String*>( oteReceiver->m_location )->m_characters[ index ];

				// Push one of the fixed ANSI Characters if possible
				if( U_IS_BMP( codePoint ) ) {
					AnsiString::CodeUnit ansiCodeUnit = 0;
					if( codePoint == 0 || ( ansiCodeUnit = VirtualMachine::Current().Characters().UnicodeToAnsi( codePoint ) ) != 0 ) {
						CharOte* oteResult = Character::NewAnsi( static_cast<AnsiString::CodeUnit>( ansiCodeUnit ) );
						*newSp = ToOop( oteResult );
						return newSp;
					}
				}

				// Otherwise return a full UTF-32 Character
				CharOte* character = reinterpret_cast<CharOte*>( ObjectMemory::NewPointerObject( Pointers.ClassCharacter ) );
				SmallInteger code = ( static_cast<SmallInteger>( StringEncoding::Utf32 ) << 24 ) | codePoint;
				character->m_location->m_code = IntegerObjectOf( code );
				character->BeImmutable();
				*newSp = ToOop( character );
				ZeroCountTable::Add( (Ote*) character );
				return newSp;
			}
			break;
		}

		default:
			// Unrecognised encoding
			__assume( false );
			return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
		}

		// Index out of range
		return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
	}

	// Index argument not a SmallInteger
	return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
}

Oop* StringPrimitives::AtPut( Oop* const sp, primargcount_t )
{
	Oop* const newSp = sp - 2;
	Ote* __restrict oteReceiver = FromOop<Ote*>( *newSp );
	const Oop oopIndex = *( sp - 1 );
	if( IsIntegerObject( oopIndex ) ) {
		const SmallInteger index = IntegerValueOf( oopIndex ) - 1;
		const ptrdiff_t receiverSize = oteReceiver->BytesSizeForUpdate();
		// Note that we don't mask off the immutability bit, so if receiver immutable, size will be < 0, and the condition will be false
		if( index >= 0 ) {
			const Oop oopValue = *sp;
			if( !IsIntegerObject( oopValue ) && FromOop<const Ote*>( oopValue )->m_oteClass == Pointers.ClassCharacter ) {
				SmallInteger code = IntegerValueOf( FromOop<const CharOte*>( oopValue )->m_location->m_code );
				char32_t codeUnit = code & 0x1fffff;

				switch( oteReceiver->m_oteClass->m_location->m_instanceSpec.encoding ) {
				case StringEncoding::Ansi:
					if( index < receiverSize ) {
						AnsiString::CodeUnit* const __restrict psz = reinterpret_cast<AnsiStringOte*>( oteReceiver )->m_location->m_characters;

						// Ascii characters are the same in all encodings
						if( __isascii( codeUnit ) ) {
							psz[ index ] = static_cast<AnsiString::CodeUnit>( codeUnit );
							*newSp = oopValue;
							return newSp;
						} else {
							switch( static_cast<StringEncoding>( code >> 24 ) ) {
							case StringEncoding::Ansi: // Ansi char into Ansi string
								psz[ index ] = static_cast<AnsiString::CodeUnit>( codeUnit );
								*newSp = oopValue;
								return newSp;

							case StringEncoding::Utf8:
								// UTF-8 surrogate char into Ansi string - cannot be handled here
								break;

							case StringEncoding::Utf16: // UTF-16 char into Ansi string - almost certainly invalid, since we should only have UTF-16 encoded chars for surrogates
							case StringEncoding::Utf32: // UTF-32 char into Ansi string - probably invalid, since we should only have UTF-32 encoded chars for non-ANSI code points
								if( U_IS_BMP( codeUnit ) ) {
									AnsiString::CodeUnit ansi = VirtualMachine::Current().Characters().UnicodeToAnsi( codeUnit );
									if( ansi != 0 ) {
										ASSERT( codeUnit > 0 && !U_IS_SURROGATE( codeUnit ) );
										psz[ index ] = ansi;
										*newSp = oopValue;
										return newSp;
									} else if( codeUnit == VirtualMachine::Current().Characters().UnicodeReplacementChar() ) {
										psz[ index ] = VirtualMachine::Current().Characters().AnsiReplacementChar();
										*newSp = oopValue;
										return newSp;
									}
								}

								// Value is not a valid code point for an ANSI string
								break;

							default:
								// Unrecognised character encoding
								__assume( false );
								return Primitive::Failure( _PrimitiveFailureCode::IllegalCharacter );
							}

							return Primitive::Failure( _PrimitiveFailureCode::UnmappableCharacter );
						}
					}
					break;

				case StringEncoding::Utf8:
					if( index < receiverSize / static_cast<ptrdiff_t>( sizeof( Utf8String::CodeUnit ) ) ) {
						Utf8String::CodeUnit* psz = reinterpret_cast<Utf8StringOte*>( oteReceiver )->m_location->m_characters;

						if( __isascii( codeUnit ) || static_cast<StringEncoding>( code >> 24 ) == StringEncoding::Utf8 ) {
							psz[ index ] = static_cast<Utf8String::CodeUnit>( codeUnit );
							*newSp = oopValue;
							return newSp;
						}
						// else the non-ascii/non-UTF8 char will require multiple bytes and can't be at:put:
						return Primitive::Failure( _PrimitiveFailureCode::UnmappableCharacter );
					}
					break;

				case StringEncoding::Utf16:
					if( index < receiverSize / static_cast<ptrdiff_t>( sizeof( Utf16String::CodeUnit ) ) ) {
						Utf16String::CodeUnit* psz = reinterpret_cast<Utf16StringOte*>( oteReceiver )->m_location->m_characters;

						if( __isascii( codeUnit ) ) {
							psz[ index ] = static_cast<Utf16String::CodeUnit>( codeUnit );
							*newSp = oopValue;
							return newSp;
						} else {
							switch( static_cast<StringEncoding>( code >> 24 ) ) {
							case StringEncoding::Ansi:
								// Non-ascii Ansi char into Utf16 string. Will always go.
								psz[ index ] = VirtualMachine::Current().Characters().AnsiToUnicode( codeUnit & 0xFF );
								*newSp = oopValue;
								return newSp;

							case StringEncoding::Utf8:
								// Surrogate UTF-8 char into Utf16 string - invalid, since we can't translate surrogates
								break;

							case StringEncoding::Utf16:
								// UTF-16 char into Utf16 string - always goes
								psz[ index ] = static_cast<Utf16String::CodeUnit>( codeUnit );
								*newSp = oopValue;
								return newSp;

							case StringEncoding::Utf32:
								// UTF-32 char into Utf16 string - will usually go
								if( U_IS_BMP( codeUnit ) ) {
									psz[ index ] = static_cast<Utf16String::CodeUnit>( codeUnit );
									*newSp = oopValue;
									return newSp;
								}
								// else outside the range of a single UTF-16 code unit (e.g. symbols)
								break;

							default:
								// Unrecognised character encoding
								__assume( false );
								return Primitive::Failure( _PrimitiveFailureCode::IllegalCharacter );
							}

							// Can't store the char in a UTF-16 encoded string
							return Primitive::Failure( _PrimitiveFailureCode::UnmappableCharacter );
						}
					}
					break;

				case StringEncoding::Utf32:
					if( index < receiverSize / static_cast<ptrdiff_t>( sizeof( Utf32String::CodeUnit ) ) ) {
						Utf32String::CodeUnit* const __restrict psz = reinterpret_cast<Utf32StringOte*>( oteReceiver )->m_location->m_characters;

						if( __isascii( codeUnit ) ) {
							psz[ index ] = static_cast<Utf32String::CodeUnit>( codeUnit );
							*newSp = oopValue;
							return newSp;
						} else {
							switch( static_cast<StringEncoding>( code >> 24 ) ) {
							case StringEncoding::Ansi:
								// Non-ascii Ansi char into Utf16 string. Will always go.
								psz[ index ] = VirtualMachine::Current().Characters().AnsiToUnicode( codeUnit & 0xff );
								*newSp = oopValue;
								return newSp;

							case StringEncoding::Utf8:
							case StringEncoding::Utf16:
								// Surrogate UTF-8/16 char into Utf32 string - invalid, since we can't translate surrogates in isolation
								return Primitive::Failure( _PrimitiveFailureCode::UnmappableCharacter );

							case StringEncoding::Utf32:
								// UTF-32 char into Utf16 string - will always go unless the character is invalid
								if( U_IS_UNICODE_CHAR( codeUnit ) ) {
									psz[ index ] = static_cast<Utf32String::CodeUnit>( codeUnit );
									*newSp = oopValue;
									return newSp;
								}
								break;

							default:
								// Unrecognised character encoding
								__assume( false );
								break;
							}

							// Can't store the char in a UTF-32 encoded string
							return Primitive::Failure( _PrimitiveFailureCode::IllegalCharacter );
						}
					}
					break;

				default:
					__assume( false );
					// Unrecognised receiver string encoding
					return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
				}
			} else {
				// Value is not a Character
				return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
			}

			// Index out of range or immutable string
			return Primitive::Failure( receiverSize < 0 ? _PrimitiveFailureCode::AccessViolation : _PrimitiveFailureCode::OutOfBounds );
		} else {
			return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Index is not strictly positive
		}
	} else {
		// Index argument not a SmallInteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

// Equal does not use the comparison template because the result is a Boolean, not an Integer
//
Oop* StringPrimitives::Equal( Oop* sp, primargcount_t argc )
{
	Oop oopArg = *sp;
	const Ote* oteReceiver = FromOop<const Ote*>( *( sp - 1 ) );
	if( !IsIntegerObject( oopArg ) ) {
		const Ote* oteArg = FromOop<const Ote*>( oopArg );
		if( oteArg != oteReceiver ) {
			if( oteArg->IsNullTerminated() ) {
				// Could double-dispatch this rather than handling all this in one
				// primitive, or at least define one primitive for each string class, but it would mean
				// adding quite a lot of methods, so this keeps the St side cleaner by hiding the switch in the VM.
				// This should also be faster as the intermediate conversions can usually be performed on the stack
				// and so do not require any allocations.
				bool equal = AnyStringCompare<bool, EqualA, EqualW, true>( oteReceiver, oteArg );
				*( sp - 1 ) = ToOop( equal ? Pointers.True : Pointers.False );
				return sp - 1;
			} else {
				// Arg not a null terminated byte object
				return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
			}
		} else {
			// Identical, therefore equal
			*( sp - 1 ) = ToOop( Pointers.True );
			return sp - 1;
		}
	} else {
		// Arg is a SmallInteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

Oop* StringPrimitives::AsUtf16String( Oop* const sp, primargcount_t )
{
	const Ote* receiver = FromOop<const Ote*>( *sp );
	switch( receiver->m_oteClass->m_location->m_instanceSpec.encoding ) {
	case StringEncoding::Ansi: {
		Utf16StringOte* answer = Utf16String::New<CP_ACP>(
			reinterpret_cast<const AnsiStringOte*>( receiver )->m_location->m_characters, receiver->Size() );
		*sp = ToOop( answer );
		ZeroCountTable::Add( (Ote*) answer );
		return sp;
	}
	case StringEncoding::Utf8: {
		Utf16StringOte* answer = Utf16String::New<CP_UTF8>(
			reinterpret_cast<const Utf8StringOte*>( receiver )->m_location->m_characters, receiver->Size() );
		*sp = ToOop( answer );
		ZeroCountTable::Add( (Ote*) answer );
		return sp;
	}
	case StringEncoding::Utf16: {
		return sp;
	}
	case StringEncoding::Utf32:
		// TODO: Implement conversion for UTF-32
		return Primitive::Failure( _PrimitiveFailureCode::NotImplemented );

	default:
		// Unrecognised encoding
		__assume( false );
		return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
	}
}

Oop* StringPrimitives::AsUtf8String( Oop* const sp, primargcount_t )
{
	const Ote* receiver = FromOop<const Ote*>( *sp );
	BehaviorOte* oteClass = receiver->m_oteClass;
	switch( receiver->m_oteClass->m_location->m_instanceSpec.encoding ) {
	case StringEncoding::Ansi: {
		// Assume some kind of Ansi string
		Utf8StringOte* answer = Utf8String::NewFromAnsi(
			reinterpret_cast<const AnsiStringOte*>( receiver )->m_location->m_characters, receiver->Size() );
		*sp = ToOop( answer );
		ZeroCountTable::Add( (Ote*) answer );
		return sp;
	}

	case StringEncoding::Utf8:
		return sp;

	case StringEncoding::Utf16: {
		Utf8StringOte* answer = Utf8String::New(
			reinterpret_cast<const Utf16StringOte*>( receiver )->m_location->m_characters, receiver->Size() / sizeof( Utf16String::CodeUnit ) );
		*sp = ToOop( answer );
		ZeroCountTable::Add( (Ote*) answer );
		return sp;
	}
	case StringEncoding::Utf32:
		// TODO: Implement conversion for UTF-32
		return Primitive::Failure( _PrimitiveFailureCode::NotImplemented );

	default:
		// Unrecognised encoding - fail the primitive
		__assume( false );
		return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
	}
}

Oop* StringPrimitives::AsAnsiString( Oop* const sp, primargcount_t )
{
	const Ote* receiver = FromOop<const Ote*>( *sp );
	BehaviorOte* oteClass = receiver->m_oteClass;
	switch( receiver->m_oteClass->m_location->m_instanceSpec.encoding ) {
	case StringEncoding::Ansi: {
		AnsiStringOte* answer = AnsiString::New(
			reinterpret_cast<const AnsiStringOte*>( receiver )->m_location->m_characters, receiver->Size() );
		*sp = ToOop( answer );
		ZeroCountTable::Add( (Ote*) answer );
		return sp;
	}
	case StringEncoding::Utf8: {
		AnsiStringOte* answer = AnsiString::NewFromUtf8(
			reinterpret_cast<const Utf8StringOte*>( receiver )->m_location->m_characters, receiver->Size() );
		*sp = ToOop( answer );
		ZeroCountTable::Add( (Ote*) answer );
		return sp;
	}
	case StringEncoding::Utf16: {
		AnsiStringOte* answer = AnsiString::New(
			reinterpret_cast<const Utf16StringOte*>( receiver )->m_location->m_characters, receiver->Size() / sizeof( Utf16String::CodeUnit ) );
		*sp = ToOop( answer );
		ZeroCountTable::Add( (Ote*) answer );
		return sp;
	}
	case StringEncoding::Utf32:
		// TODO: Implement conversion for UTF-32
		return Primitive::Failure( _PrimitiveFailureCode::NotImplemented );

	default:
		// Unrecognised encoding - fail the primitive
		__assume( false );
		return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
	}
}

Oop* StringPrimitives::Concatenate( Oop* const sp, primargcount_t )
{
	Oop oopArg = *sp;
	const Ote* oteReceiver = FromOop<const Ote*>( *( sp - 1 ) );
	if( !IsIntegerObject( oopArg ) ) {
		const Ote* oteArg = FromOop<const Ote*>( oopArg );
		if( oteArg->IsNullTerminated() ) {
			// Should probably double-dispatch this rather than handling all this in one
			// primitive, or at least define one primitive for each string class
			switch( ENCODING_PAIR( oteReceiver->m_oteClass->m_location->m_instanceSpec.encoding, oteArg->m_oteClass->m_location->m_instanceSpec.encoding ) ) {
			case ENCODING_PAIR( StringEncoding::Ansi, StringEncoding::Ansi ): {
				size_t cbPrefix = oteReceiver->Size();
				size_t cbSuffix = oteArg->Size();
				auto oteAnswer = AnsiString::New( cbPrefix + cbSuffix );
				LPSTR psz = reinterpret_cast<AnsiStringOte*>( oteAnswer )->m_location->m_characters;
				memcpy( psz, reinterpret_cast<const AnsiStringOte*>( oteReceiver )->m_location->m_characters, cbPrefix );
				memcpy( psz + cbPrefix, reinterpret_cast<const AnsiStringOte*>( oteArg )->m_location->m_characters, cbSuffix + sizeof( char ) );
				*( sp - 1 ) = ToOop( oteAnswer );
				ZeroCountTable::Add( reinterpret_cast<Ote*>( oteAnswer ) );
			} break;

			case ENCODING_PAIR( StringEncoding::Utf8, StringEncoding::Utf8 ): {
				size_t cbPrefix = oteReceiver->Size();
				size_t cbSuffix = oteArg->Size();
				auto oteAnswer = Utf8String::New( cbPrefix + cbSuffix );
				auto psz = oteAnswer->m_location->m_characters;
				memcpy( psz, reinterpret_cast<const Utf8StringOte*>( oteReceiver )->m_location->m_characters, cbPrefix );
				memcpy( psz + cbPrefix, reinterpret_cast<const Utf8StringOte*>( oteArg )->m_location->m_characters, cbSuffix + sizeof( char ) );
				*( sp - 1 ) = ToOop( oteAnswer );
				ZeroCountTable::Add( reinterpret_cast<Ote*>( oteAnswer ) );
			} break;

			case ENCODING_PAIR( StringEncoding::Ansi, StringEncoding::Utf8 ): {
				// Ansi, UTF-8 => UTF-8; but we have to translate to translate via UTF16
				Utf16StringBuffer utf16( VirtualMachine::Current().Characters().AnsiCodePage(), reinterpret_cast<const AnsiStringOte*>( oteReceiver )->m_location->m_characters, oteReceiver->Size() );
				size_t cbPrefix = utf16.ToUtf8();
				size_t cbSuffix = oteArg->Size();
				auto oteAnswer = Utf8String::New( cbPrefix + cbSuffix );
				auto psz = oteAnswer->m_location->m_characters;
				utf16.ToUtf8( psz, cbPrefix );
				memcpy( psz + cbPrefix, reinterpret_cast<const Utf8StringOte*>( oteArg )->m_location->m_characters, cbSuffix + sizeof( char ) );
				*( sp - 1 ) = ToOop( oteAnswer );
				ZeroCountTable::Add( reinterpret_cast<Ote*>( oteAnswer ) );
			} break;

			case ENCODING_PAIR( StringEncoding::Ansi, StringEncoding::Utf16 ): {
				// Ansi, UTF-16 => UTF-16
				LPCSTR pszReceiver = reinterpret_cast<const AnsiStringOte*>( oteReceiver )->m_location->m_characters;
				size_t cchReceiver = oteReceiver->Size();
				int cwchPrefix = ::MultiByteToWideChar( VirtualMachine::Current().Characters().AnsiCodePage(), 0, pszReceiver, static_cast<int>( cchReceiver ), nullptr, 0 );
				size_t cbSuffix = oteArg->Size();
				size_t cwchSuffix = cbSuffix / sizeof( Utf16String::CodeUnit );
				auto oteAnswer = Utf16String::New( cwchPrefix + cwchSuffix );
				Utf16String::CodeUnit* pwszAnswer = oteAnswer->m_location->m_characters;
				::MultiByteToWideChar( VirtualMachine::Current().Characters().AnsiCodePage(), 0, pszReceiver, static_cast<int>( cchReceiver ), (LPWSTR) pwszAnswer, cwchPrefix );
				memcpy( pwszAnswer + cwchPrefix, reinterpret_cast<const Utf16StringOte*>( oteArg )->m_location->m_characters, cbSuffix + sizeof( Utf16String::CodeUnit ) );
				*( sp - 1 ) = ToOop( oteAnswer );
				ZeroCountTable::Add( reinterpret_cast<Ote*>( oteAnswer ) );
			} break;

			case ENCODING_PAIR( StringEncoding::Utf8, StringEncoding::Ansi ): {
				// UTF-8, Ansi => UTF-8; but we have to translate to translate via UTF16
				// TODO: Implement a direct ANSI to UTF-8 translation

				Utf16StringBuffer utf16( VirtualMachine::Current().Characters().AnsiCodePage(), reinterpret_cast<const AnsiStringOte*>( oteArg )->m_location->m_characters, oteArg->Size() );
				size_t cbSuffix = utf16.ToUtf8();
				size_t cbPrefix = oteReceiver->Size();
				size_t cbAnswer = cbPrefix + cbSuffix;
				auto oteAnswer = Utf8String::New( cbAnswer );
				Utf8String::CodeUnit* psz = oteAnswer->m_location->m_characters;
				memcpy( psz, reinterpret_cast<const Utf8StringOte*>( oteReceiver )->m_location->m_characters, cbPrefix );
				utf16.ToUtf8( psz + cbPrefix, cbSuffix );
				psz[ cbAnswer ] = '\0';
				*( sp - 1 ) = ToOop( oteAnswer );
				ZeroCountTable::Add( reinterpret_cast<Ote*>( oteAnswer ) );
			} break;

			case ENCODING_PAIR( StringEncoding::Utf8, StringEncoding::Utf16 ): {
				// Since both encodings can represent any string, we return a result that is the same class as the receiver, i.e.
				// UTF-8, Utf16 => UTF-8
				const Utf16String::CodeUnit* pArgChars = reinterpret_cast<const Utf16StringOte*>( oteArg )->m_location->m_characters;
				size_t cwchSuffix = oteArg->Size() / sizeof( Utf16String::CodeUnit );
				int cbSuffix = ::WideCharToMultiByte( CP_UTF8, 0, (LPCWCH) pArgChars, static_cast<int>( cwchSuffix ), nullptr, 0, nullptr, nullptr );
				ASSERT( cbSuffix >= 0 );
				size_t cbPrefix = oteReceiver->Size();
				auto oteAnswer = Utf8String::New( cbPrefix + cbSuffix );
				Utf8String::CodeUnit* psz = oteAnswer->m_location->m_characters;
				memcpy( psz, reinterpret_cast<const Utf8StringOte*>( oteReceiver )->m_location->m_characters, cbPrefix );
				::WideCharToMultiByte( CP_UTF8, 0, (LPCWCH) pArgChars, static_cast<int>( cwchSuffix + 1 ), reinterpret_cast<LPSTR>( psz + cbPrefix ), cbSuffix + 1, nullptr, nullptr );
				*( sp - 1 ) = ToOop( oteAnswer );
				ZeroCountTable::Add( reinterpret_cast<Ote*>( oteAnswer ) );
			} break;

			case ENCODING_PAIR( StringEncoding::Utf16, StringEncoding::Ansi ): {
				// Ansi, UTF-16 => UTF-16
				LPCSTR pszArg = reinterpret_cast<const AnsiStringOte*>( oteArg )->m_location->m_characters;
				size_t cchArg = oteArg->Size();
				int cwchSuffix = ::MultiByteToWideChar( VirtualMachine::Current().Characters().AnsiCodePage(), 0, pszArg, static_cast<int>( cchArg ), nullptr, 0 );
				ASSERT( cwchSuffix >= 0 );
				size_t cbPrefix = oteReceiver->Size();
				size_t cwchPrefix = cbPrefix / sizeof( Utf16String::CodeUnit );
				auto oteAnswer = Utf16String::New( cwchPrefix + cwchSuffix );
				Utf16String::CodeUnit* pwsz = oteAnswer->m_location->m_characters;
				memcpy( pwsz, reinterpret_cast<const Utf16StringOte*>( oteReceiver )->m_location->m_characters, cbPrefix );
				::MultiByteToWideChar( VirtualMachine::Current().Characters().AnsiCodePage(), 0, pszArg, static_cast<int>( cchArg + 1 ), (LPWSTR) pwsz + cwchPrefix, cwchSuffix + 1 );
				*( sp - 1 ) = ToOop( oteAnswer );
				ZeroCountTable::Add( reinterpret_cast<Ote*>( oteAnswer ) );
			} break;

			case ENCODING_PAIR( StringEncoding::Utf16, StringEncoding::Utf8 ): {
				// Since both encodings can represent any string, we return a result that is the same class as the receiver, i.e.
				// UTF-16, Utf8 => UTF-16
				auto pszArg = reinterpret_cast<const Utf8StringOte*>( oteArg )->m_location->m_characters;
				size_t cbArg = oteArg->Size();
				int cwchSuffix = ::MultiByteToWideChar( CP_UTF8, 0, reinterpret_cast<LPCCH>( pszArg ), static_cast<int>( cbArg ), nullptr, 0 );
				size_t cbPrefix = oteReceiver->Size();
				size_t cwchPrefix = cbPrefix / sizeof( Utf16String::CodeUnit );
				auto oteAnswer = Utf16String::New( cwchPrefix + cwchSuffix );
				Utf16String::CodeUnit* pwszAnswer = oteAnswer->m_location->m_characters;
				const Utf16String::CodeUnit* pwszReceiver = reinterpret_cast<const Utf16StringOte*>( oteReceiver )->m_location->m_characters;
				memcpy( pwszAnswer, pwszReceiver, cbPrefix );
				::MultiByteToWideChar( CP_UTF8, 0, reinterpret_cast<LPCCH>( pszArg ), static_cast<int>( cbArg + 1 ), (LPWSTR) pwszAnswer + cwchPrefix, cwchSuffix + 1 );
				*( sp - 1 ) = ToOop( oteAnswer );
				ZeroCountTable::Add( reinterpret_cast<Ote*>( oteAnswer ) );
			} break;

			case ENCODING_PAIR( StringEncoding::Utf16, StringEncoding::Utf16 ): {
				// UTF-16, UTF-16 => UTF-16
				size_t cbPrefix = oteReceiver->Size();
				size_t cbSuffix = oteArg->Size();
				Utf16StringOte* oteAnswer = reinterpret_cast<Utf16StringOte*>( ObjectMemory::NewUninitializedNullTermObject<Utf16String>( cbPrefix + cbSuffix ) );
				auto pbAnswer = reinterpret_cast<uint8_t*>( oteAnswer->m_location->m_characters );
				memcpy( pbAnswer, reinterpret_cast<const Utf16StringOte*>( oteReceiver )->m_location->m_characters, cbPrefix );
				memcpy( pbAnswer + cbPrefix, reinterpret_cast<const Utf16StringOte*>( oteArg )->m_location->m_characters, cbSuffix + sizeof( Utf16String::CodeUnit ) );
				*( sp - 1 ) = ToOop( oteAnswer );
				ZeroCountTable::Add( reinterpret_cast<Ote*>( oteAnswer ) );
			} break;

			case ENCODING_PAIR( StringEncoding::Ansi, StringEncoding::Utf32 ):
			case ENCODING_PAIR( StringEncoding::Utf8, StringEncoding::Utf32 ):
			case ENCODING_PAIR( StringEncoding::Utf16, StringEncoding::Utf32 ):
			case ENCODING_PAIR( StringEncoding::Utf32, StringEncoding::Utf32 ):
			case ENCODING_PAIR( StringEncoding::Utf32, StringEncoding::Ansi ):
			case ENCODING_PAIR( StringEncoding::Utf32, StringEncoding::Utf8 ):
			case ENCODING_PAIR( StringEncoding::Utf32, StringEncoding::Utf16 ):
				return Primitive::Failure( _PrimitiveFailureCode::NotImplemented );

			default:
				// Unrecognised encoding pair - fail the primitive
				return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
			}

			return sp - 1;
		} else {
			// Arg not a null terminated byte object
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
		}
	} else {
		// Arg is a SmallInteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

Oop* StringPrimitives::AsUtf32String( Oop* const sp, primargcount_t )
{
	const Ote* receiver = FromOop<const Ote*>( *sp );
	switch( receiver->m_oteClass->m_location->m_instanceSpec.encoding ) {
	case StringEncoding::Ansi:
	case StringEncoding::Utf8:
	case StringEncoding::Utf16:
		// TODO: Implement conversions to UTF-32 strings
		return Primitive::Failure( _PrimitiveFailureCode::NotImplemented );

	case StringEncoding::Utf32:
		return sp;

	default:
		// Unrecognised encoding - fail the primitive.
		__assume( false );
		return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
	}
}

///////////////////////////////////////////////////////////////////////////////
// Primitive templates
//
// The primitive table holds the instantiations listed at the end of this
// file. Its entries are only called through the table, so the bodies don't
// need to be visible there.

template <auto OpA, auto OpW>
Oop* StringPrimitives::Compare( Oop* const sp, primargcount_t )
{
	Oop oopArg = *sp;
	const Ote* oteReceiver = FromOop<const Ote*>( *( sp - 1 ) );
	if( !IsIntegerObject( oopArg ) ) {
		const Ote* oteArg = FromOop<const Ote*>( oopArg );
		if( oteArg != oteReceiver ) {
			if( oteArg->IsNullTerminated() ) {
				// Could double-dispatch this rather than handling all this in one
				// primitive, or at least define one primitive for each string class, but it would mean
				// adding quite a lot of methods, so this keeps the St side cleaner by hiding the switch in the VM.
				// This should also be faster as the intermediate conversions can usually be performed on the stack
				// and so do not require any allocations.
				int cmp = AnyStringCompare<int, OpA, OpW>( oteReceiver, oteArg );
				*( sp - 1 ) = IntegerObjectOf( cmp );
				return sp - 1;
			} else {
				// Arg not a null terminated byte object
				return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
			}
		} else {
			// Identical
			*( sp - 1 ) = ZeroPointer;
			return sp - 1;
		}
	} else {
		// Arg is a SmallInteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

///////////////////////////////////////////////////////////////////////////////
// The instantiations in the primitive table

template Oop* StringPrimitives::Compare<StringPrimitives::CmpA, StringPrimitives::CmpW>( Oop* const, primargcount_t );
template Oop* StringPrimitives::Compare<StringPrimitives::CmpIgnoreCaseA, StringPrimitives::CmpIgnoreCaseW>( Oop* const, primargcount_t );
template Oop* StringPrimitives::Compare<StringPrimitives::CmpOrdinalA, StringPrimitives::CmpOrdinalW>( Oop* const, primargcount_t );
