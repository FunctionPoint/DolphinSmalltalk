/******************************************************************************

	File: StreamPrimitives.cpp

	Description:

	The Stream primitives (class StreamPrimitives).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "VirtualMachine.h"
#include "StreamPrimitives.h"
#include "StackResult.h"

// Smalltalk classes
#include "StClassDescription.h"
#include "StStream.h"
#include "StArray.h"
#include "StByteArray.h"
#include "StString.h"
#include "StInteger.h"
#include "StCharacter.h"

#include "Utf16StringBuffer.h"

using namespace St;

// ICU macro U8_NEXT triggers runtime check #1, and
#pragma runtime_checks( "c", off )

// This primitive handles PositionableStream>>next, but only for Arrays, Strings and ByteArrays
// The stream's index is advanced before the result replaces the stream on the stack: a new object as the result goes into
// the ZCT, and if that is reconciled, the stream is freed when nothing else refers to it.
// Unary message, so does not modify stack pointer
Oop* StreamPrimitives::Next( Oop* const sp, primargcount_t )
{
	PosStreamOte* streamPointer = FromOop<PosStreamOte*>( *sp ); // Access receiver

	// Only works for subclasses of PositionableStream (or look alikes)
	// ASSERT(!IsIntegerObject(streamPointer) && ObjectMemory::IsKindOf(streamPointer, Pointers.ClassPositionableStream));

	PositionableStream* readStream = streamPointer->m_location;

	// Ensure valid stream - unusually this validity check is included in the Blue Book spec
	// and appears to be implemented in most Smalltalks, so we implement here too.
	if( IsIntegerObject( readStream->m_index ) && IsIntegerObject( readStream->m_readLimit ) ) {

		SmallInteger index = IntegerValueOf( readStream->m_index );
		SmallInteger limit = IntegerValueOf( readStream->m_readLimit );

		if( index >= 0 && index < limit ) {
			Ote* oteBuf = readStream->m_array;
			BehaviorOte* bufClass = oteBuf->m_oteClass;

			if( oteBuf->IsNullTerminated() ) {
				StringEncoding encoding = reinterpret_cast<const StringClass*>( bufClass->m_location )->Encoding();
				switch( encoding ) {
				case StringEncoding::Ansi: {
					if( static_cast<size_t>( index ) < oteBuf->BytesSize() ) {
						auto ansiCodeUnit = static_cast<uint8_t>( reinterpret_cast<AnsiStringOte*>( oteBuf )->m_location->m_characters[ index ] );
						// When incrementing the index we must allow for it overflowing a SmallInteger, even though
						// this is extremely unlikely in practice
						readStream->m_index = Integer::NewSigned32WithRef( index + 1 );
						StackResult::CodePoint( sp, static_cast<char32_t>( VirtualMachine::Current().Characters().AnsiToUnicode( ansiCodeUnit ) ) );
						return sp;
					}
					return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
				}

				case StringEncoding::Utf8: {
					size_t size = oteBuf->BytesSize();
					if( static_cast<size_t>( index ) < size ) {
						const Utf8String::CodeUnit* psz = reinterpret_cast<Utf8StringOte*>( oteBuf )->m_location->m_characters;

						SmallInteger codePoint;
						// The macro (from icucommon.h) advances the index as well as calculating the code point
						U8_NEXT( psz, index, static_cast<SmallInteger>( size ), codePoint );

						if( U_IS_UNICODE_CHAR( codePoint ) ) {
							readStream->m_index = Integer::NewSigned32WithRef( index );
							StackResult::CodePoint( sp, codePoint );
							return sp;
						}

						return Primitive::Failure( _PrimitiveFailureCode::IllegalCharacter ); // Malformed UTF-8, or at end of buffer over larger string, or at bad offset
					}

					// Out of bounds
					return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
				} break;

				case StringEncoding::Utf16: {
					Utf16StringOte* oteString = reinterpret_cast<Utf16StringOte*>( oteBuf );

					size_t size = oteString->BytesSize();
					if( static_cast<size_t>( index ) < size / sizeof( Utf16String::CodeUnit ) ) {
						const Utf16String::CodeUnit* pwsz = oteString->m_location->m_characters;
						SmallInteger codePoint;
						// The macro (from icucommon.h) advances the index as well as calculating the code point
						U16_NEXT( pwsz, index, size, codePoint );

						if( U_IS_UNICODE_CHAR( codePoint ) && !U16_IS_SURROGATE( codePoint ) ) {
							readStream->m_index = Integer::NewSigned32WithRef( index );
							StackResult::CodePoint( sp, codePoint );
							return sp;
						}

						return Primitive::Failure( _PrimitiveFailureCode::IllegalCharacter ); // Malformed UTF-16, or reading starting at an invalid offset
					}

					return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
				} break;

				case StringEncoding::Utf32: {
					Utf32StringOte* oteString = reinterpret_cast<Utf32StringOte*>( oteBuf );

					size_t size = oteString->BytesSize();
					if( static_cast<size_t>( index ) < size / sizeof( Utf32String::CodeUnit ) ) {
						Utf32String::CodeUnit codePoint = oteString->m_location->m_characters[ index ];

						if( U_IS_UNICODE_CHAR( codePoint ) ) {
							readStream->m_index = Integer::NewSigned32WithRef( index + 1 );
							StackResult::CodePoint( sp, codePoint );
							return sp;
						}

						return Primitive::Failure( _PrimitiveFailureCode::IllegalCharacter ); // Invalid code point
					}

					return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
				} break;

				default:
					__assume( false );
					return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
				}
			}

			// We also support ByteArrays in our Next (unlike BB).
			else if( bufClass == Pointers.ClassByteArray ) {
				ByteArrayOte* oteBytes = reinterpret_cast<ByteArrayOte*>( oteBuf );
				if( static_cast<size_t>( index ) < oteBytes->BytesSize() ) {
					*sp = IntegerObjectOf( oteBytes->m_location->m_elements[ index ] );
					readStream->m_index = Integer::NewSigned32WithRef( index + 1 );
					return sp;
				}
				return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
			}

			else if( bufClass == Pointers.ClassArray ) {
				ArrayOte* oteArray = reinterpret_cast<ArrayOte*>( oteBuf );
				if( static_cast<size_t>( index ) < oteArray->PointersSize() ) {
					*sp = oteArray->m_location->m_elements[ index ];
					readStream->m_index = Integer::NewSigned32WithRef( index + 1 );
					return sp;
				}
				return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
			}

			return Primitive::Failure( _PrimitiveFailureCode::NotSupported ); // Collection cannot be handled by primitive, rely on Smalltalk code
		}

		return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // index not in range 0<index<limit
	}

	return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure ); // Receiver fails invariant check
}
#pragma runtime_checks( "c", restore )

// This primitive handles WriteStream>>nextPut:, but only for Arrays, Strings & ByteArrays
// It is fairly long complex because of the new support for String encodings, for which there are quite a lot of cases.
Oop* StreamPrimitives::NextPut( Oop* const sp, primargcount_t )
{
	Oop* newSp = sp - 1;
	WriteStreamOte* streamPointer = FromOop<WriteStreamOte*>( *newSp ); // Access receiver under argument
	WriteStream* writeStream = streamPointer->m_location;

	// Ensure valid stream
	if( IsIntegerObject( writeStream->m_index ) && IsIntegerObject( writeStream->m_writeLimit ) ) {
		SmallInteger index = IntegerValueOf( writeStream->m_index );
		SmallInteger limit = IntegerValueOf( writeStream->m_writeLimit );

		// Within the bounds of the limit?
		if( index >= 0 && index < limit ) {
			Ote* oteBuf = writeStream->m_array;
			Oop value = *( sp );

			if( oteBuf->IsBytes() ) {
				if( oteBuf->IsNullTerminated() ) {
					if( ObjectMemory::FetchClassOf( value ) == Pointers.ClassCharacter ) {
						Character* character = FromOop<CharOte*>( value )->m_location;
						auto codeUnit = character->CodeUnit();

						switch( reinterpret_cast<StringClass*>( oteBuf->m_oteClass->m_location )->Encoding() ) {
						case StringEncoding::Ansi: {
							AnsiStringOte* oteStringBuf = reinterpret_cast<AnsiStringOte*>( oteBuf );

							// Writing into an Ansi string - can only write one byte at a time
							if( index < oteStringBuf->SizeForUpdate() ) {
								char32_t codePoint = MAX_UCSCHAR + 1;

								switch( character->Encoding() ) {
								case StringEncoding::Ansi:
									oteStringBuf->m_location->m_characters[ index ] = codeUnit & 0xff;
									writeStream->m_index = Integer::NewSigned32WithRef( index + 1 ); // Increment the stream index
									*newSp = value;
									return newSp;

								case StringEncoding::Utf8:
									if( __isascii( codeUnit ) )
										codePoint = codeUnit;
									// else not a valid UTF-8 code unit to store in an Ansi string
									break;

								case StringEncoding::Utf16:
									codePoint = codeUnit;
									break;

								case StringEncoding::Utf32:
									codePoint = codeUnit;
									break;

								default:
									_assume( false );
									return Primitive::Failure( _PrimitiveFailureCode::IllegalCharacter );
								}

								AnsiString::CodeUnit ch = 0;
								if( codePoint == 0 || ( U_IS_BMP( codePoint ) && ( ch = VirtualMachine::Current().Characters().UnicodeToAnsi( codePoint ) ) != 0 ) ) {
									oteStringBuf->m_location->m_characters[ index ] = ch;
									writeStream->m_index = Integer::NewSigned32WithRef( index + 1 ); // Increment the stream index
									*newSp = value;
									return newSp;
								}

								return Primitive::Failure( _PrimitiveFailureCode::UnmappableCharacter ); // Invalid code unit for Ansi string
							} else
								return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds of Ansi string
						}

						case StringEncoding::Utf8: {
							// Write into a Utf8String - could possibly write more than one byte, so have to check bounds for each Character encoding

							Utf8StringOte* oteStringBuf = reinterpret_cast<Utf8StringOte*>( oteBuf );
							auto codeUnit = character->CodeUnit();
							char32_t codePoint = MAX_UCSCHAR + 1;

							switch( character->Encoding() ) {
							case StringEncoding::Ansi:
								// Ansi character - may require more than one byte to represent in UTF-8
								codePoint = VirtualMachine::Current().Characters().AnsiToUnicode( codeUnit & 0xff );
								break;

							case StringEncoding::Utf8:
								// UTF-8 Character into UTF-8 string, write it directly as is (so will also work for surrogates)
								if( index < oteStringBuf->SizeForUpdate() ) {
									oteStringBuf->m_location->m_characters[ index ] = static_cast<Utf8String::CodeUnit>( codeUnit );
									writeStream->m_index = Integer::NewSigned32WithRef( index + 1 ); // Increment the stream index
									*newSp = value;
									return newSp;
								}

							case StringEncoding::Utf16:
								// UTF-16 Character: We can only write these to a UTF-8 string if they are not surrogates, but detect surrogates below
							case StringEncoding::Utf32:
								// Full Unicode code point - we can encode any of these in UTF-8, though it may require up to 4 bytes.
								codePoint = codeUnit;
								break;

							default:
								// Unrecognised character encoding
								__assume( false );
								return Primitive::Failure( _PrimitiveFailureCode::IllegalCharacter );
							}

							// Now we have a code point, we can encode it in UTF-8 (if not a surrogate)
							if( __isascii( codePoint ) ) {
								// Single byte encoding

								if( index < oteStringBuf->SizeForUpdate() ) {
									oteStringBuf->m_location->m_characters[ index ] = static_cast<Utf8String::CodeUnit>( codePoint );
									writeStream->m_index = Integer::NewSigned32WithRef( index + 1 ); // Increment the stream index
									*newSp = value;
									return newSp;
								}

								return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds
							} else if( codePoint < 0x800 ) {
								// Two byte encoding

								if( index + 1 < limit && index + 1 < oteStringBuf->SizeForUpdate() ) {
									Utf8String::CodeUnit* pChars = oteStringBuf->m_location->m_characters;
									pChars[ index ] = 0xC0 | static_cast<Utf8String::CodeUnit>( codePoint >> 6 );
									pChars[ index + 1 ] = 0x80 | static_cast<Utf8String::CodeUnit>( codePoint & 0x3f );
									writeStream->m_index = Integer::NewSigned32WithRef( index + 2 ); // Increment the stream index
									*newSp = value;
									return newSp;
								}

								return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds
							} else if( U_IS_BMP( codePoint ) ) {
								if( !U_IS_SURROGATE( codePoint ) ) {
									// Three byte encoding
									if( index + 2 < limit && index + 2 < oteStringBuf->SizeForUpdate() ) {
										Utf8String::CodeUnit* pChars = oteStringBuf->m_location->m_characters;
										pChars[ index ] = 0xe0 | static_cast<Utf8String::CodeUnit>( codePoint >> 12 );
										pChars[ index + 1 ] = 0x80 | static_cast<Utf8String::CodeUnit>( ( codePoint >> 6 ) & 0x3f );
										pChars[ index + 2 ] = 0x80 | static_cast<Utf8String::CodeUnit>( codePoint & 0x3f );
										writeStream->m_index = Integer::NewSigned32WithRef( index + 3 ); // Increment the stream index
										*newSp = value;
										return newSp;
									}

									return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds
								}
							} else if( codePoint <= MAX_UCSCHAR && !U_IS_UNICODE_NONCHAR( codePoint ) ) {
								// Four byte encoding
								if( index + 3 < limit && index + 3 < oteStringBuf->SizeForUpdate() ) {
									Utf8String::CodeUnit* pChars = oteStringBuf->m_location->m_characters;
									pChars[ index ] = 0xf0 | static_cast<Utf8String::CodeUnit>( codePoint >> 18 );
									pChars[ index + 1 ] = 0x80 | static_cast<Utf8String::CodeUnit>( ( codePoint >> 12 ) & 0x3f );
									pChars[ index + 2 ] = 0x80 | static_cast<Utf8String::CodeUnit>( ( codePoint >> 6 ) & 0x3f );
									pChars[ index + 3 ] = 0x80 | static_cast<Utf8String::CodeUnit>( codePoint & 0x3f );
									writeStream->m_index = Integer::NewSigned32WithRef( index + 4 ); // Increment the stream index
									*newSp = value;
									return newSp;
								}

								return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds
							}

							return Primitive::Failure( _PrimitiveFailureCode::IllegalCharacter ); // Invalid code point
						}

						case StringEncoding::Utf16: {
							// Writing into a UTF-16 string

							Utf16StringOte* oteStringBuf = reinterpret_cast<Utf16StringOte*>( oteBuf );
							char32_t codePoint = MAX_UCSCHAR + 1;

							switch( character->Encoding() ) {
							case StringEncoding::Ansi:
								// Ansi encoded char, can never require more than one UTF-16 code point
								codePoint = VirtualMachine::Current().Characters().AnsiToUnicode( codeUnit );
								break;

							case StringEncoding::Utf8:
								// UTF-8 encoded char, can only write these if not surrogates
								if( __isascii( codeUnit ) )
									codePoint = codeUnit;
								else
									return Primitive::Failure( _PrimitiveFailureCode::UnmappableCharacter );

							case StringEncoding::Utf16:
								// UTF-16 into UTF-16, can just write it, whether a surrogate or not
								if( index < oteStringBuf->SizeForUpdate() ) {
									oteStringBuf->m_location->m_characters[ index ] = static_cast<Utf16String::CodeUnit>( codeUnit );
									writeStream->m_index = Integer::NewSigned32WithRef( index + 1 ); // Increment the stream index
									*newSp = value;
									return newSp;
								} else {
									return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds
								}

							case StringEncoding::Utf32:
								codePoint = codeUnit;
								break;

							default:
								// Unrecognised encoding
								__assume( false );
								return Primitive::Failure( _PrimitiveFailureCode::IllegalCharacter );
							}

							if( U_IS_UNICODE_CHAR( codePoint ) ) {
								if( U_IS_BMP( codePoint ) ) {
									// One 16-bit code unit

									if( index < oteStringBuf->SizeForUpdate() ) {
										oteStringBuf->m_location->m_characters[ index ] = static_cast<Utf16String::CodeUnit>( codePoint );
										writeStream->m_index = Integer::NewSigned32WithRef( index + 1 ); // Increment the stream index
										*newSp = value;
										return newSp;
									} else {
										return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds
									}
								} else {
									// Two 16-bit code units

									if( index + 1 < limit && index + 1 < oteStringBuf->SizeForUpdate() ) {
										codePoint -= 0x10000;
										Utf16String::CodeUnit* pChars = oteStringBuf->m_location->m_characters;
										pChars[ index ] = 0xd800 + static_cast<Utf16String::CodeUnit>( ( codePoint >> 10 ) & 0xffff );
										pChars[ index + 1 ] = 0xdc00 + static_cast<Utf16String::CodeUnit>( codePoint & 0x3ff );
										writeStream->m_index = Integer::NewSigned32WithRef( index + 2 ); // Increment the stream index
										*newSp = value;
										return newSp;
									} else {
										return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds
									}
								}
							} else {
								return Primitive::Failure( _PrimitiveFailureCode::IllegalCharacter ); // Invalid code point
							}
						}

						case StringEncoding::Utf32: {
							// Writing into a Utf32 string
							Utf32StringOte* oteStringBuf = reinterpret_cast<Utf32StringOte*>( oteBuf );

							if( index < oteStringBuf->SizeForUpdate() ) {
								char32_t codePoint = MAX_UCSCHAR + 1;

								switch( character->Encoding() ) {
								case StringEncoding::Ansi:
									codePoint = VirtualMachine::Current().Characters().AnsiToUnicode( codeUnit );
									break;

								case StringEncoding::Utf8:
									if( __isascii( codeUnit ) ) {
										codePoint = codeUnit;
									} else {
										// else: UTF-8 surrogate, not a valid code unit for UTF-32
										return Primitive::Failure( _PrimitiveFailureCode::UnmappableCharacter );
									}
									break;

								case StringEncoding::Utf16:
									// UTF-16 surrogates detected below
								case StringEncoding::Utf32:
									codePoint = codeUnit;
									break;
								default:
									__assume( false );
									return Primitive::Failure( _PrimitiveFailureCode::IllegalCharacter );
								}

								if( U_IS_UNICODE_CHAR( codePoint ) ) {
									oteStringBuf->m_location->m_characters[ index ] = codePoint;
									writeStream->m_index = Integer::NewSigned32WithRef( index + 1 ); // Increment the stream index
									*newSp = value;
									return newSp;
								} else {
									return Primitive::Failure( _PrimitiveFailureCode::IllegalCharacter ); // Invalid code point
								}
							}
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds
						}
						default:
							// Unrecogised string encoding of the buffer
							__assume( false );
							return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
						}
					}

					// Not a character
					return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
				}

				else if( oteBuf->m_oteClass == Pointers.ClassByteArray ) {
					if( IsIntegerObject( value ) ) {
						SmallUinteger intValue = IntegerValueOf( value );
						if( intValue <= 255 ) {
							ByteArrayOte* oteByteArray = reinterpret_cast<ByteArrayOte*>( oteBuf );

							if( index < limit && index < oteByteArray->SizeForUpdate() ) {
								oteByteArray->m_location->m_elements[ index ] = static_cast<uint8_t>( intValue );

								// Increment the stream index
								writeStream->m_index = Integer::NewSigned32WithRef( index + 1 );
								// Return the argument
								*newSp = value;
								return newSp;
							}

							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds
						}
					}

					return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Attempt to put non-SmallInteger or out of range 0..255
				}
			} else if( oteBuf->m_oteClass == Pointers.ClassArray ) {
				ArrayOte* oteArray = reinterpret_cast<ArrayOte*>( oteBuf );

				// In bounds of Array?
				if( index < limit && index < oteArray->SizeForUpdate() ) {
					Array* buf = oteArray->m_location;
					// We must ref. count value here as we're storing into a heap object slot
					ObjectMemory::StorePointerWithValue( buf->m_elements[ index ], value );

					// Increment the stream index
					writeStream->m_index = Integer::NewSigned32WithRef( index + 1 );
					// Return the value
					*newSp = value;
					return newSp;
				}

				return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds
			}

			// Primitive response not supported for the streamed over collection
			return Primitive::Failure( _PrimitiveFailureCode::NotSupported );
		}

		// Out of bounds of limit
		return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
	}

	// Invalid stream
	return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
}

// Read basic elements from a stream. In the case of character streams, will read individual integer code units (unlike Next, which reads whole characters
// potentially assembling them from more than one code unit)
Oop* StreamPrimitives::BasicNext( Oop* const sp, primargcount_t )
{
	PosStreamOte* streamPointer = FromOop<PosStreamOte*>( *sp ); // Access receiver

	PositionableStream* readStream = streamPointer->m_location;

	// Ensure valid stream - unusually this validity check is included in the Blue Book spec
	// and appears to be implemented in most Smalltalks, so we implement here too.
	if( IsIntegerObject( readStream->m_index ) && IsIntegerObject( readStream->m_readLimit ) ) {

		SmallInteger index = IntegerValueOf( readStream->m_index );
		SmallInteger limit = IntegerValueOf( readStream->m_readLimit );

		if( index >= 0 && index < limit ) {
			Ote* oteBuf = readStream->m_array;
			BehaviorOte* bufClass = oteBuf->m_oteClass;

			if( oteBuf->IsBytes() ) {
				switch( ObjectMemory::GetBytesElementSize( reinterpret_cast<BytesOte*>( oteBuf ) ) ) {
				case ByteElementSize::Bytes:
					if( static_cast<size_t>( index ) < oteBuf->BytesSize() ) {
						uint8_t value = reinterpret_cast<BytesOte*>( oteBuf )->m_location->m_fields[ index ];
						*sp = IntegerObjectOf( value );
						readStream->m_index = Integer::NewSigned32WithRef( index + 1 );
						return sp;
					} else
						// Out of bounds
						return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

				case ByteElementSize::Words:
					if( static_cast<size_t>( index ) < ( oteBuf->BytesSize() / 2 ) ) {
						uint16_t value = reinterpret_cast<WordsOte*>( oteBuf )->m_location->m_fields[ index ];
						*sp = IntegerObjectOf( value );
						readStream->m_index = Integer::NewSigned32WithRef( index + 1 );
						return sp;
					} else
						// Out of bounds
						return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

				case ByteElementSize::Quads:
					if( static_cast<size_t>( index ) < ( oteBuf->BytesSize() / 4 ) ) {
						uint32_t value = reinterpret_cast<QuadsOte*>( oteBuf )->m_location->m_fields[ index ];
						readStream->m_index = Integer::NewSigned32WithRef( index + 1 );
						StackResult::Unsigned32( sp, value );
						return sp;
					} else
						// Out of bounds
						return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

				default:
					__assume( false );
					return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
				}
			}

			else if( bufClass == Pointers.ClassArray ) {
				ArrayOte* oteArray = reinterpret_cast<ArrayOte*>( oteBuf );
				if( static_cast<size_t>( index ) < oteArray->PointersSize() ) {
					*sp = oteArray->m_location->m_elements[ index ];
					readStream->m_index = Integer::NewSigned32WithRef( index + 1 );
					return sp;
				}
				return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
			}

			return Primitive::Failure( _PrimitiveFailureCode::NotSupported ); // Collection cannot be handled by primitive, rely on Smalltalk code
		}

		return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // index not in range 0<index<limit
	}

	return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure ); // Receiver fails invariant check
}

// Like NextPut, but always writes an integer element. For a ByteArray, this will be a byte. For a string, it will be a code unit.
Oop* StreamPrimitives::BasicNextPut( Oop* const sp, primargcount_t )
{
	Oop value = *sp;
	if( IsIntegerObject( value ) ) {
		Oop* newSp = sp - 1;
		WriteStreamOte* streamPointer = FromOop<WriteStreamOte*>( *newSp ); // Access receiver under argument
		WriteStream* writeStream = streamPointer->m_location;

		// If the position or limits have overflowed SmallInteger range, then the primitive can't handle the request
		if( IsIntegerObject( writeStream->m_index ) && IsIntegerObject( writeStream->m_writeLimit ) ) {
			SmallInteger index = IntegerValueOf( writeStream->m_index );
			SmallInteger limit = IntegerValueOf( writeStream->m_writeLimit );
			Ote* oteBuf = writeStream->m_array;

			if( oteBuf->IsBytes() ) {
				value = IntegerValueOf( value );

				switch( ObjectMemory::GetBytesElementSize( reinterpret_cast<BytesOte*>( oteBuf ) ) ) {
				case ByteElementSize::Bytes:
					if( value <= 0xFF ) {
						if( index < limit && index < oteBuf->BytesSizeForUpdate() ) {
							reinterpret_cast<BytesOte*>( oteBuf )->m_location->m_fields[ index ] = value;
							writeStream->m_index = Integer::NewSigned32WithRef( index + 1 ); // Increment the stream index
							*newSp = value;
							return newSp;
						}
						return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds
					}
					return Primitive::Failure( _PrimitiveFailureCode::IntegerOutOfRange ); // Arg too large

				case ByteElementSize::Words:
					if( value <= 0xffff ) {
						if( index < limit && index < oteBuf->BytesSizeForUpdate() / 2 ) {
							reinterpret_cast<WordsOte*>( oteBuf )->m_location->m_fields[ index ] = value;
							writeStream->m_index = Integer::NewSigned32WithRef( index + 1 ); // Increment the stream index
							*newSp = value;
							return newSp;
						}
						return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds
					}
					return Primitive::Failure( _PrimitiveFailureCode::IntegerOutOfRange ); // Arg too large

				case ByteElementSize::Quads:
					if( index < limit && index < oteBuf->BytesSizeForUpdate() / 4 ) {
						reinterpret_cast<QuadsOte*>( oteBuf )->m_location->m_fields[ index ] = value;
						writeStream->m_index = Integer::NewSigned32WithRef( index + 1 ); // Increment the stream index
						*newSp = value;
						return newSp;
					}
					return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds

				default:
					// Unrecognised encoding, primitive response not available
					__assume( false );
					return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
				}
			} else if( oteBuf->m_oteClass == Pointers.ClassArray ) {
				auto oteArray = reinterpret_cast<ArrayOte*>( oteBuf );
				// In bounds of Array?
				if( index < limit && index < oteArray->SizeForUpdate() ) {
					Array* buf = oteArray->m_location;
					// We must ref. count value here as we're storing into a heap object slot
					ObjectMemory::StorePointerWithValue( buf->m_elements[ index ], value );

					// Increment the stream index
					writeStream->m_index = Integer::NewSigned32WithRef( index + 1 );
					// Return the value
					*newSp = value;
					return newSp;
				}

				return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds
			}
			// else: Primitive response not supported for the streamed over collection
			return Primitive::Failure( _PrimitiveFailureCode::NotSupported );
		}

		// Invalid stream
		return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
	}

	// Invalid argument
	return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
}

// Non-standard, but has very beneficial effect on performance
Oop* StreamPrimitives::NextPutAll( Oop* const sp, primargcount_t )
{
	auto streamPointer = FromOop<WriteStreamOte*>( *( sp - 1 ) ); // Access receiver under argument
	auto writeStream = streamPointer->m_location;

	// If the position or limits have overflowed SmallInteger range, then the primitive can't handle the request
	if( IsIntegerObject( writeStream->m_index ) && IsIntegerObject( writeStream->m_writeLimit ) ) {
		SmallInteger index = IntegerValueOf( writeStream->m_index );
		SmallInteger limit = IntegerValueOf( writeStream->m_writeLimit );

		if( index >= 0 ) {
			Oop value = *( sp );
			if( IsIntegerObject( value ) )
				return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
			auto oteValue = FromOop<Ote*>( value );

			auto oteBuf = writeStream->m_array;
			auto bufClass = oteBuf->m_oteClass;

			size_t newIndex;

			if( oteBuf->IsBytes() ) {
				if( oteBuf->IsNullTerminated() ) {
					if( !oteValue->IsNullTerminated() )
						return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
					auto oteStringArg = reinterpret_cast<StringOte*>( oteValue );

					switch( ENCODING_PAIR( oteBuf->m_oteClass->m_location->m_instanceSpec.encoding, oteStringArg->m_oteClass->m_location->m_instanceSpec.encoding ) ) {
					case ENCODING_PAIR( StringEncoding::Ansi, StringEncoding::Ansi ): {
						auto oteStringBuf = reinterpret_cast<AnsiStringOte*>( oteBuf.get() );
						auto oteAnsiString = FromOop<AnsiStringOte*>( value );
						auto str = oteAnsiString->m_location;

						size_t valueSize = oteAnsiString->BytesSize();
						newIndex = static_cast<size_t>( index ) + valueSize;

						if( newIndex > static_cast<size_t>( limit ) ) // Beyond write limit
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

						if( static_cast<ptrdiff_t>( newIndex ) > oteStringBuf->SizeForUpdate() )
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Attempt to write off end of buffer

						memcpy( oteStringBuf->m_location->m_characters + index, str->m_characters, valueSize );
					} break;

					case ENCODING_PAIR( StringEncoding::Utf8, StringEncoding::Utf8 ): {
						auto oteStringBuf = reinterpret_cast<Utf8StringOte*>( oteBuf.get() );
						auto oteUtf8String = reinterpret_cast<Utf8StringOte*>( oteStringArg );
						auto str = oteUtf8String->m_location;

						size_t valueSize = oteUtf8String->BytesSize();
						newIndex = static_cast<size_t>( index ) + valueSize;

						if( newIndex > static_cast<size_t>( limit ) ) // Beyond write limit
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

						if( static_cast<ptrdiff_t>( newIndex ) > oteStringBuf->SizeForUpdate() )
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Attempt to write off end of buffer

						memcpy( oteStringBuf->m_location->m_characters + index, str->m_characters, valueSize );
					} break;

					case ENCODING_PAIR( StringEncoding::Ansi, StringEncoding::Utf8 ):
					case ENCODING_PAIR( StringEncoding::Ansi, StringEncoding::Utf16 ):
					case ENCODING_PAIR( StringEncoding::Ansi, StringEncoding::Utf32 ): {
						// Fail it because the UTF arg may not be representable in ANSI.
						// The Smalltalk backup code can decided what to do.
						return Primitive::Failure( _PrimitiveFailureCode::UnmappableCharacter );
					} break;

					case ENCODING_PAIR( StringEncoding::Utf8, StringEncoding::Ansi ): {
						// UTF-8, Ansi => Can write after translation, but we have to go indirectly via UTF16
						// TODO: Implement a direct ANSI to UTF-8 translation
						auto oteStringBuf = reinterpret_cast<Utf8StringOte*>( oteBuf.get() );
						Utf16StringBuffer utf16( VirtualMachine::Current().Characters().AnsiCodePage(), reinterpret_cast<const AnsiStringOte*>( oteStringArg )->m_location->m_characters, oteStringArg->Size() );
						size_t valueSize = utf16.ToUtf8();

						newIndex = static_cast<size_t>( index ) + valueSize;

						if( newIndex > static_cast<size_t>( limit ) ) // Beyond write limit
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

						if( static_cast<ptrdiff_t>( newIndex ) > oteStringBuf->SizeForUpdate() )
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Attempt to write off end of buffer

						utf16.ToUtf8( oteStringBuf->m_location->m_characters + index, valueSize );
					} break;

					case ENCODING_PAIR( StringEncoding::Utf8, StringEncoding::Utf16 ): {
						// Since both encodings can represent any string, we return a result that is the same class as the receiver, i.e.
						// UTF-8, Utf16 => UTF-8
						auto oteStringBuf = reinterpret_cast<Utf8StringOte*>( oteBuf.get() );
						const Utf16String::CodeUnit* pArgChars = reinterpret_cast<const Utf16StringOte*>( oteStringArg )->m_location->m_characters;
						size_t cwchArg = oteStringArg->Size() / sizeof( Utf16String::CodeUnit );
						int cbArg = ::WideCharToMultiByte( CP_UTF8, 0, (LPCWCH) pArgChars, static_cast<int>( cwchArg ), nullptr, 0, nullptr, nullptr );
						ASSERT( cbArg >= 0 );
						size_t valueSize = cbArg;

						newIndex = static_cast<size_t>( index ) + valueSize;

						if( newIndex > static_cast<size_t>( limit ) ) // Beyond write limit
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

						if( static_cast<ptrdiff_t>( newIndex ) > oteStringBuf->SizeForUpdate() )
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Attempt to write off end of buffer (or immutable)

						auto pchDest = oteStringBuf->m_location->m_characters;
						::WideCharToMultiByte( CP_UTF8, 0, (LPCWCH) pArgChars, static_cast<int>( cwchArg ), reinterpret_cast<LPSTR>( pchDest + index ), cbArg, nullptr, nullptr );
					} break;

					case ENCODING_PAIR( StringEncoding::Utf16, StringEncoding::Ansi ): {
						auto oteStringBuf = reinterpret_cast<Utf16StringOte*>( oteBuf.get() );
						auto pszArg = reinterpret_cast<const AnsiStringOte*>( oteStringArg )->m_location->m_characters;
						size_t cchArg = oteStringArg->Size();
						int cwchArg = ::MultiByteToWideChar( VirtualMachine::Current().Characters().AnsiCodePage(), 0, pszArg, static_cast<int>( cchArg ), nullptr, 0 );
						ASSERT( cwchArg >= 0 );
						size_t valueSize = cwchArg;
						newIndex = static_cast<size_t>( index ) + valueSize;

						if( newIndex > static_cast<size_t>( limit ) ) // Beyond write limit
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

						if( static_cast<ptrdiff_t>( newIndex ) > oteStringBuf->SizeForUpdate() )
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Attempt to write off end of buffer (or immutable)

						auto pwsz = oteStringBuf->m_location->m_characters;
						::MultiByteToWideChar( VirtualMachine::Current().Characters().AnsiCodePage(), 0, pszArg, static_cast<int>( cchArg ), (LPWSTR) pwsz + index, cwchArg );
					} break;

					case ENCODING_PAIR( StringEncoding::Utf16, StringEncoding::Utf8 ): {
						auto oteStringBuf = reinterpret_cast<Utf16StringOte*>( oteBuf.get() );
						auto pszArg = reinterpret_cast<const Utf8StringOte*>( oteStringArg )->m_location->m_characters;
						size_t cchArg = oteStringArg->Size();
						int cwchArg = ::MultiByteToWideChar( CP_UTF8, 0, (LPCCH) pszArg, static_cast<int>( cchArg ), nullptr, 0 );
						ASSERT( cwchArg >= 0 );
						size_t valueSize = cwchArg;
						newIndex = static_cast<size_t>( index ) + valueSize;

						if( newIndex > static_cast<size_t>( limit ) ) // Beyond write limit
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

						if( static_cast<ptrdiff_t>( newIndex ) > oteStringBuf->SizeForUpdate() )
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Attempt to write off end of buffer (or immutable)

						auto pwsz = oteStringBuf->m_location->m_characters;
						::MultiByteToWideChar( CP_UTF8, 0, (LPCCH) pszArg, static_cast<int>( cchArg ), reinterpret_cast<LPWSTR>( pwsz + index ), cwchArg );
					} break;

					case ENCODING_PAIR( StringEncoding::Utf16, StringEncoding::Utf16 ): {
						auto oteStringBuf = reinterpret_cast<Utf16StringOte*>( oteBuf.get() );
						auto oteUtf16String = reinterpret_cast<Utf16StringOte*>( oteStringArg );
						auto str = oteUtf16String->m_location;

						size_t valueSize = oteUtf16String->BytesSize() / sizeof( Utf16String::CodeUnit );
						newIndex = static_cast<size_t>( index ) + valueSize;

						if( newIndex > static_cast<size_t>( limit ) ) // Beyond write limit
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

						if( static_cast<ptrdiff_t>( newIndex ) > oteStringBuf->SizeForUpdate() )
							return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Attempt to write off end of buffer (or immutable)

						auto pwsz = oteStringBuf->m_location->m_characters;
						memcpy( pwsz + index, str->m_characters, valueSize * sizeof( Utf16String::CodeUnit ) );
					} break;
					default:
						// Unrecognised encoding pair - fail the primitive
						return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
					}
				} else if( bufClass == Pointers.ClassByteArray ) {
					auto oteBytesBuf = reinterpret_cast<ByteArrayOte*>( oteBuf.get() );

					if( ObjectMemory::FetchClassOf( value ) != bufClass )
						return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Attempt to put non-ByteArray

					auto oteBytes = FromOop<ByteArrayOte*>( value );
					auto bytes = oteBytes->m_location;
					size_t valueSize = oteBytes->BytesSize();
					newIndex = static_cast<size_t>( index ) + valueSize;

					if( newIndex > static_cast<size_t>( limit ) ) // Beyond write limit
						return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

					if( static_cast<ptrdiff_t>( newIndex ) > oteBytesBuf->SizeForUpdate() )
						return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Attempt to write off end of buffer (or immutable)

					auto pb = oteBytesBuf->m_location->m_elements;
					memcpy( pb + index, bytes->m_elements, valueSize );
				} else
					return Primitive::Failure( _PrimitiveFailureCode::NotSupported );
			} else if( bufClass == Pointers.ClassArray ) {
				auto oteArrayBuf = reinterpret_cast<ArrayOte*>( oteBuf.get() );

				if( ObjectMemory::FetchClassOf( value ) != Pointers.ClassArray )
					return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Attempt to put non-Array

				auto oteArray = FromOop<ArrayOte*>( value );
				auto array = oteArray->m_location;
				size_t valueSize = oteArray->PointersSize();
				newIndex = static_cast<size_t>( index ) + valueSize;

				if( newIndex > static_cast<size_t>( limit ) ) // Beyond write limit
					return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

				if( static_cast<ptrdiff_t>( newIndex ) > oteArrayBuf->SizeForUpdate() )
					return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Attempt to write off end of buffer (or immutable)

				auto pTarget = oteArrayBuf->m_location->m_elements;

				for( auto i = 0u; i < valueSize; i++ )
					ObjectMemory::StorePointerWithValue( pTarget[ index + i ], array->m_elements[ i ] );
			} else
				return Primitive::Failure( _PrimitiveFailureCode::NotSupported );

			writeStream->m_index = Integer::NewUnsigned32WithRef( static_cast<uint32_t>( newIndex ) ); // Increment the stream index

			// As we no longer pop stack here, the receiver is still under the argument
			*( sp - 1 ) = value;

			return sp - 1;
		}

		return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // stream position negative
	}

	return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure ); // Primitive response not possible for state of Stream
}

// The primitive handles PositionableStream>>atEnd, but only for arrays/strings
Oop* StreamPrimitives::AtEnd( Oop* const sp, primargcount_t )
{
	PosStreamOte* streamPointer = FromOop<PosStreamOte*>( *sp ); // Access receiver
	PositionableStream* readStream = streamPointer->m_location;

	// Ensure valid stream (see BBB p632)
	Oop index = readStream->m_index;
	Oop readLimit = readStream->m_readLimit;
	if( IsIntegerObject( index ) && IsIntegerObject( readLimit ) ) {
		Ote* oteBuf = readStream->m_array;
		BehaviorOte* bufClass = readStream->m_array->m_oteClass;

		if( oteBuf->IsNullTerminated() || bufClass == Pointers.ClassByteArray ) {
			*sp = ToOop( index >= readLimit || ( static_cast<size_t>( IntegerValueOf( index ) ) >= readStream->m_array->BytesSize() )
											 ? Pointers.True
											 : Pointers.False );
			return sp;
		} else if( bufClass == Pointers.ClassArray ) {
			*sp = ToOop( index >= readLimit || ( static_cast<size_t>( IntegerValueOf( index ) ) >= readStream->m_array->PointersSize() )
											 ? Pointers.True
											 : Pointers.False );
			return sp;
		}

		return Primitive::Failure( _PrimitiveFailureCode::NotSupported ); // Doesn't work for non-Strings/ByteArrays/Arrays, or if out of bounds
	}
	return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
}

// This primitive handles PositionableStream>>nextSDWORD, but only for byte-arrays
// Unary message, so does not modify stack pointer
Oop* StreamPrimitives::NextInt32( Oop* const sp, primargcount_t )
{
	PosStreamOte* streamPointer = FromOop<PosStreamOte*>( *sp ); // Access receiver
	PositionableStream* readStream = streamPointer->m_location;

	// Ensure valid stream - unusually this validity check is included in the Blue Book spec
	// and appears to be implemented in most Smalltalks, so we implement here too.
	if( !IsIntegerObject( readStream->m_index ) ||
		!IsIntegerObject( readStream->m_readLimit ) )
		return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure ); // Receiver fails invariant check

	SmallInteger index = IntegerValueOf( readStream->m_index );
	SmallInteger limit = IntegerValueOf( readStream->m_readLimit );

	// Is the current index within the limits of the collection?
	// Remember that the index is 1 based (it's a Smalltalk index), and we're 0 based,
	// so we don't need to increment it until after we've got the next object
	if( index < 0 || index >= limit )
		return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // No, fail it

	Ote* oteBuf = readStream->m_array;
	BehaviorOte* bufClass = oteBuf->m_oteClass;

	if( bufClass != Pointers.ClassByteArray )
		return Primitive::Failure( _PrimitiveFailureCode::NotSupported ); // Collection cannot be handled by primitive, rely on Smalltalk code

	ByteArrayOte* oteBytes = reinterpret_cast<ByteArrayOte*>( oteBuf );

	const auto newIndex = index + sizeof( int32_t );
	if( static_cast<size_t>( newIndex ) > oteBytes->BytesSize() )
		return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

	const Oop oopNewIndex = IntegerObjectOf( newIndex );
	if( static_cast<SmallInteger>( oopNewIndex ) < 0 )
		return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // index overflowed SmallInteger range

	// When incrementing the index we must allow for it overflowing a SmallInteger, even though
	// this is extremely unlikely in practice
	readStream->m_index = oopNewIndex;

	// Receiver is overwritten
	ByteArray* byteArray = oteBytes->m_location;

	*sp = Integer::NewSigned32( *reinterpret_cast<int32_t*>( byteArray->m_elements + index ) );
	ZeroCountTable::AddOop( *sp );
	return sp;
}
