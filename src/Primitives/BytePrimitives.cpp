/******************************************************************************

	File: BytePrimitives.cpp

	Description:

	The byte object primitives (class BytePrimitives).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "BytePrimitives.h"

// Smalltalk classes
#include "StBehavior.h"
#include "StExternal.h" // For ExternalAddress
#include "StByteArray.h"
#include "StString.h"

using namespace St;

// Copy count bytes from src to dst, which may overlap
static void MoveBytes( uint8_t* dst, const uint8_t* src, size_t count )
{
	if( dst <= src || dst >= src + count )
		memcpy( dst, src, count );
	else {
		/*
		 * Overlapping Buffers
		 * copy from higher addresses to lower addresses
		 */
		dst = dst + count - 1;
		src = src + count - 1;

		while( count ) {
			*dst = *src;
			dst--;
			src--;
			count--;
		}
	}
}

//	This is a double dispatched primitive which knows that the argument is a byte object (though
//	we still check this to avoid GPFs), and the receiver is guaranteed to be a byte object. e.g.
//
//		aByteObject replaceBytesOf: anOtherByteObject from: start to: stop startingAt: startAt
//
Oop* BytePrimitives::ReplaceBytes( Oop* const sp, primargcount_t )
{
	Oop integerPointer = *sp;
	if( !IsIntegerObject( integerPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter4 ); // startAt is not an integer
	SmallInteger startAt = IntegerValueOf( integerPointer );

	integerPointer = *( sp - 1 );
	if( !IsIntegerObject( integerPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter3 ); // stop is not an integer
	SmallInteger stop = IntegerValueOf( integerPointer );

	integerPointer = *( sp - 2 );
	if( !IsIntegerObject( integerPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 ); // start is not an integer
	SmallInteger start = IntegerValueOf( integerPointer );

	Ote* argPointer = FromOop<Ote*>( *( sp - 3 ) );
	if( IsIntegerObject( argPointer ) || !argPointer->IsBytes() )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Argument MUST be a byte object

	// Empty move if stop before start, is considered valid regardless (strange but true)
	// this is the convention adopted by most implementations.
	if( stop >= start ) {
		if( startAt < 1 || start < 1 )
			return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out-of-bounds

		// We still permit the argument to be an address to cut down on the number of primitives
		// and double dispatch methods we must implement (2 rather than 4)
		uint8_t* pTo;

		Behavior* behavior = argPointer->m_oteClass->m_location;
		if( behavior->IsIndirect() ) {
			AddressOte* oteBytes = reinterpret_cast<AddressOte*>( argPointer );
			// We don't know how big the object is the argument points at, so cannot check length
			// against stop point
			pTo = static_cast<uint8_t*>( ExternalAddress::Value( oteBytes ) );
		} else {
			// We can test that we're not going to write off the end of the argument
			auto length = argPointer->BytesSizeForUpdate();

			// We can only be in here if stop>=start, so => stop-start >= 0
			// therefore if startAt >= 1 then => stopAt >= 1, for similar
			// reasons (since stopAt >= startAt) we don't need to test
			// that startAt <= length
			if( stop > length )
				return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Bounds error (or object is immutable so size < 0)

			VariantByteObject* argBytes = reinterpret_cast<BytesOte*>( argPointer )->m_location;
			pTo = argBytes->m_fields;
		}

		BytesOte* receiverPointer = FromOop<BytesOte*>( *( sp - 4 ) );

		// Now validate that the interval specified for copying from the receiver
		// is within the bounds of the receiver (we've already tested startAt)
		{
			ptrdiff_t length = receiverPointer->BytesSize();
			// We can only be in here if stop>=start, so if start>=1, then => stop >= 1
			// furthermore if stop <= length then => start <= length
			ptrdiff_t stopAt = startAt + stop - start;
			if( stopAt > length )
				return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
		}

		// Only works for byte objects
		ASSERT( receiverPointer->IsBytes() );
		VariantByteObject* receiverBytes = receiverPointer->m_location;

		uint8_t* pFrom = receiverBytes->m_fields;

		MoveBytes( pTo + start - 1, pFrom + startAt - 1, stop - start + 1 );
	}

	// Answers the argument by moving it down over the receiver
	*( sp - 4 ) = ToOop( argPointer );
	return sp - 4;
}

//	This is a double dispatched primitive which knows that the argument is a byte object (though
//	we still check this to avoid GPFs), and the receiver is guaranteed to be an address object. e.g.
//
//		anExternalAddress replaceBytesOf: anOtherByteObject from: start to: stop startingAt: startAt
//
Oop* BytePrimitives::IndirectReplaceBytes( Oop* const sp, primargcount_t )
{
	Oop integerPointer = *sp;
	if( !IsIntegerObject( integerPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter4 ); // startAt is not an integer
	SmallInteger startAt = IntegerValueOf( integerPointer );

	integerPointer = *( sp - 1 );
	if( !IsIntegerObject( integerPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter3 ); // stop is not an integer
	SmallInteger stop = IntegerValueOf( integerPointer );

	integerPointer = *( sp - 2 );
	if( !IsIntegerObject( integerPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 ); // start is not an integer
	SmallInteger start = IntegerValueOf( integerPointer );

	Ote* argPointer = FromOop<Ote*>( *( sp - 3 ) );
	if( IsIntegerObject( argPointer ) || !argPointer->IsBytes() )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Argument MUST be a byte object

	// Empty move if stop before start, is considered valid regardless (strange but true)
	if( stop >= start ) {
		if( start < 1 || startAt < 1 )
			return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // out-of-bounds

		AddressOte* receiverPointer = FromOop<AddressOte*>( *( sp - 4 ) );
		// Only works for byte objects
		ASSERT( receiverPointer->IsBytes() );
#ifdef _DEBUG
		{
			Behavior* behavior = receiverPointer->m_oteClass->m_location;
			ASSERT( behavior->IsIndirect() );
		}
#endif

		// Because the receiver is an address, we do not know the size of the object
		// it points at, and so cannot perform any bounds checks - BEWARE
		uint8_t* pFrom = static_cast<uint8_t*>( ExternalAddress::Value( receiverPointer ) );

		// We still permit the argument to be an address to cut down on the double dispatching
		// required.
		uint8_t* pTo;
		Behavior* behavior = argPointer->m_oteClass->m_location;
		if( behavior->IsIndirect() ) {
			AddressOte* oteBytes = reinterpret_cast<AddressOte*>( argPointer );
			// Cannot check length
			pTo = static_cast<uint8_t*>( ExternalAddress::Value( oteBytes ) );
		} else {
			// Can check that not writing off the end of the argument
			int length = static_cast<int>( argPointer->BytesSize() );
			// We can only be in here if stop>=start, so => stop-start >= 0
			// therefore if startAt >= 1 then => stopAt >= 1, for similar
			// reasons (since stopAt >= startAt) we don't need to test
			// that startAt <= length
			if( stop > length )
				return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Bounds error

			VariantByteObject* argBytes = reinterpret_cast<BytesOte*>( argPointer )->m_location;
			pTo = argBytes->m_fields;
		}

		MoveBytes( pTo + start - 1, pFrom + startAt - 1, stop - start + 1 );
	}
	// Answers the argument by moving it down over the receiver
	*( sp - 4 ) = ToOop( argPointer );
	return sp - 4;
}

Oop* BytePrimitives::Equal( Oop* const sp, primargcount_t )
{
	Oop oopArg = *sp;
	BytesOte* oteReceiver = FromOop<BytesOte*>( *( sp - 1 ) );
	if( !IsIntegerObject( oopArg ) ) {
		BytesOte* oteArg = FromOop<BytesOte*>( oopArg );
		if( oteArg != oteReceiver ) {
			if( oteArg->m_oteClass == oteReceiver->m_oteClass ) {
				ASSERT( oteArg->IsBytes() );
				size_t argSize = oteArg->BytesSize();
				Oop answer = ToOop( Pointers.False );
				if( argSize == oteReceiver->BytesSize() ) {
					uint8_t* pbReceiver = oteReceiver->m_location->m_fields;
					uint8_t* pbArg = oteArg->m_location->m_fields;
					if( memcmp( pbReceiver, pbArg, argSize ) == 0 )
						answer = ToOop( Pointers.True );
				}

				*( sp - 1 ) = answer;
				return sp - 1;
			} else {
				// Arg not same type
				return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
			}
		} else {
			// Identical
			*( sp - 1 ) = ToOop( Pointers.True );
			return sp - 1;
		}
	} else {
		// Arg is a SmallInteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

uint32_t BytePrimitives::HashBytes( const uint8_t* bytes, size_t len )
{
	const uint8_t* stop = bytes + len;
	uint32_t hash = 2166136261U;

	while( bytes < stop )
		hash = ( hash ^ static_cast<uint32_t>( *bytes++ ) ) * 16777619;

	// Xor-fold down to 30 bits so it will always fit in a SmallInteger.
	// Folding gives slightly better results than just truncating
	return ( hash >> 30 ) ^ ( hash & 0x3FFFFFFF );
}

Oop* BytePrimitives::Hash( Oop* const sp, primargcount_t )
{
	BytesOte* receiver = FromOop<BytesOte*>( *sp );

	if( receiver->IsNullTerminated() ) {
		switch( receiver->m_oteClass->m_location->m_instanceSpec.encoding ) {
		case StringEncoding::Ansi: {
			// Assume some kind of Ansi string
			Utf8StringOte* utf8 = Utf8String::NewFromAnsi(
				reinterpret_cast<const AnsiStringOte*>( receiver )->m_location->m_characters, receiver->BytesSize() );
			SmallInteger hash = HashBytes( utf8->m_location->m_characters, utf8->BytesSize() );
			*sp = IntegerObjectOf( hash );
			ObjectMemory::DeallocateByteObject( reinterpret_cast<Ote*>( utf8 ) );
			return sp;
		}

		case StringEncoding::Utf8: {
			SmallInteger hash = HashBytes( reinterpret_cast<Utf8StringOte*>( receiver )->m_location->m_characters, receiver->BytesSize() );
			*sp = IntegerObjectOf( hash );
			return sp;
		}

		case StringEncoding::Utf16: {
			Utf8StringOte* utf8 = Utf8String::New(
				reinterpret_cast<const Utf16StringOte*>( receiver )->m_location->m_characters, receiver->Size() / sizeof( Utf16String::CodeUnit ) );
			SmallInteger hash = HashBytes( utf8->m_location->m_characters, utf8->BytesSize() );
			*sp = IntegerObjectOf( hash );
			ObjectMemory::DeallocateByteObject( reinterpret_cast<Ote*>( utf8 ) );
			return sp;
		}
		case StringEncoding::Utf32:
			return Primitive::Failure( _PrimitiveFailureCode::NotImplemented );

		default:
			__assume( false );
			return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
		}
	} else {
		SmallInteger hash = HashBytes( receiver->m_location->m_fields, receiver->BytesSize() );
		*sp = IntegerObjectOf( hash );
		return sp;
	}
}
