/******************************************************************************

	File: SearchPrimitives.cpp

	Description:

	The primitives that search objects (class SearchPrimitives).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "SearchPrimitives.h"

// Smalltalk classes
#include "StBehavior.h"

using namespace St;

// Uses object identity to locate the next occurrence of the argument in the receiver from
// the specified index to the specified index
Oop* SearchPrimitives::NextIndexOfFromTo( Oop* const sp, primargcount_t )
{
	Oop integerPointer = *sp;
	if( !IsIntegerObject( integerPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter3 ); // to not an integer
	const SmallInteger to = IntegerValueOf( integerPointer );

	integerPointer = *( sp - 1 );
	if( !IsIntegerObject( integerPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 ); // from not an integer
	SmallInteger from = IntegerValueOf( integerPointer );

	Oop valuePointer = *( sp - 2 );
	Ote* receiverPointer = FromOop<Ote*>( *( sp - 3 ) );

#ifdef _DEBUG
	if( IsIntegerObject( receiverPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure ); // Not valid for SmallIntegers
#endif

	Oop answer = ZeroPointer;
	if( to >= from ) {
		if( !receiverPointer->IsPointers() ) {
			// Search a byte object
			BytesOte* oteBytes = reinterpret_cast<BytesOte*>( receiverPointer );

			if( IsIntegerObject( valuePointer ) ) // Arg MUST be an Integer to be a member
			{
				const SmallUinteger byteValue = IntegerValueOf( valuePointer );
				if( byteValue < 256 ) // Only worth looking for 0..255
				{
					const SmallInteger length = static_cast<SmallInteger>( oteBytes->BytesSize() );
					// We can only be in here if to>=from, so if to>=1, then => from >= 1
					// furthermore if to <= length then => from <= length
					if( from < 1 || to > length )
						return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

					// Search is in bounds, lets do it

					VariantByteObject* bytes = oteBytes->m_location;

					from--;
					while( from < to )
						if( bytes->m_fields[ from++ ] == byteValue ) {
							answer = IntegerObjectOf( from );
							break;
						}
				}
			}
		} else {
			// Search a pointer object - but only the indexable vars

			PointersOte* oteReceiver = reinterpret_cast<PointersOte*>( receiverPointer );
			VariantObject* receiver = oteReceiver->m_location;
			Behavior* behavior = receiverPointer->m_oteClass->m_location;
			const auto length = oteReceiver->PointersSize();
			const auto fixedFields = behavior->FixedFields();

			// Similar reasoning with to/from as for byte objects, but here we need to
			// take account of the fixed fields.
			if( from < 1 || ( static_cast<size_t>( to ) + fixedFields > length ) )
				return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds

			Oop* indexedFields = receiver->m_fields + fixedFields;
			from--;
			while( from < to )
				if( indexedFields[ from++ ] == valuePointer ) {
					answer = IntegerObjectOf( from );
					break;
				}
		}

	} else
		answer = ZeroPointer; // Range is non-inclusive, cannot be there

	*( sp - 3 ) = answer;
	return sp - 3;
}

// Initialize the Boyer-Moorer skip array
static inline void BmInitSkip( const uint8_t* p, const int M, int* skip )
{
	for( auto j = 0; j < 256; j++ )
		skip[ j ] = M;
	for( auto j = 0; j < M; j++ )
		skip[ p[ j ] ] = M - j - 1;
}

// Returns -1 for not found, or zero based index if found
static int BmSearch( const uint8_t* string, const int N, const uint8_t* p, const int M, /*const int* skip, */ const int startAt )
{
	int skip[ 256 ];
	BmInitSkip( p, M, skip );

	const int n = N - startAt;
	const uint8_t* a = string + startAt;

	int i, j;
	for( i = j = M - 1; j >= 0; j--, i-- ) {
		uint8_t c;
		while( ( c = a[ i ] ) != p[ j ] ) {
			const int t = skip[ c ];
			i += ( M - j > t ) ? M - j : t;
			if( i >= n )
				return -1;
			j = M - 1;
			_ASSERTE( i >= 0 );
			_ASSERTE( j >= 0 );
		}
	}
	return i + 1 + startAt;
}

static int BruteSearch( const uint8_t* a, const int N, const uint8_t* p, const int M, const int startAt )
{
	int i, j;
	for( i = startAt, j = 0; j < M && i < N; i++, j++ ) {
		if( a[ i ] != p[ j ] ) {
			i -= j;
			j = -1;
		}
	}
	return j == M ? i - M : -1;
}

// N.B. startAt is now zero based
static inline int FindSubstring( const uint8_t* a, const int N, const uint8_t* p, const int M, const int startAt )
{
	// In order for it to be worth initiating the skip array, we have to have enough characters to search
	return N >= 512
			   ? BmSearch( a, N, p, M, /*NULL, */ startAt )
			   : BruteSearch( a, N, p, M, startAt );
}

// Locates the first occurrence of the argument (a byte string of the receiver's class) in the
// receiver at or after the specified index. Answers its index, or 0 if there is none.
Oop* SearchPrimitives::StringSearch( Oop* const sp, primargcount_t )
{
	Oop integerPointer = *sp;
	if( IsIntegerObject( integerPointer ) ) {
		const SmallInteger startingAt = IntegerValueOf( integerPointer );

		Oop oopSubString = *( sp - 1 );
		BytesOte* oteReceiver = FromOop<BytesOte*>( *( sp - 2 ) );

		if( ObjectMemory::FetchClassOf( oopSubString ) == oteReceiver->m_oteClass ) {
			// We know it can't be a SmallInteger because it has the same class as the receiver
			BytesOte* oteSubString = FromOop<BytesOte*>( oopSubString );

			VariantByteObject* bytesPattern = oteSubString->m_location;
			VariantByteObject* bytesReceiver = oteReceiver->m_location;
			const int M = static_cast<int>( oteSubString->BytesSize() );
			const int N = static_cast<int>( oteReceiver->BytesSize() );

			// Check 'startingAt' is in range
			if( startingAt > 0 ) {
				SmallInteger nOffset = M == 0 || ( ( startingAt + M ) - 1 > N )
										   ? -1
										   : FindSubstring( bytesReceiver->m_fields, N, bytesPattern->m_fields, M, static_cast<int>( startingAt - 1 ) );

				*( sp - 2 ) = IntegerObjectOf( nOffset + 1 );
				return sp - 2;
			} else {
				return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // out of bounds
			}
		} else {
			// Receiver and substring are of different classes (e.g. String and UnicodeString) - fall back on Smalltalk code
			// TODO: Consider double-dispatching to this prim
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
		}
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 ); // startingAt not an integer
	}
}
