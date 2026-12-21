/******************************************************************************

	File: ExternalBufferPrimitives.cpp

	Description:

	The external buffer primitives (class ExternalBufferPrimitives).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "ExternalBufferPrimitives.h"
#include "StackResult.h"
#include "StByteArray.h"
#include "StExternal.h"
#include "StFloat.h"

#include <cmath>
#include <cstring>
#include <limits>

#ifndef _DEBUG
// #pragma optimize("s", on)
#pragma auto_inline( off )
#endif

using namespace St;

Oop* ExternalBufferPrimitives::AddressOf( Oop* const sp, primargcount_t argCount )
{
	StackResult::UIntPtr( sp, reinterpret_cast<uintptr_t>( FromOop<Ote*>( *sp )->m_location ) );
	return sp;
}

Oop* ExternalBufferPrimitives::BytesIsNull( Oop* const sp, primargcount_t argCount )
{
	AddressOte* oteBytes = FromOop<AddressOte*>( *sp );
	// A pointer-sized object (an address or handle) or a 32-bit one (a DWORD)
	size_t size = oteBytes->BytesSize();
	if( size == sizeof( uintptr_t ) || size == sizeof( uint32_t ) ) {
		*sp = ToOop( ExternalAddress::Value( oteBytes ) == nullptr ? Pointers.True : Pointers.False );
		return sp;
	} else
		return Primitive::Failure( _PrimitiveFailureCode::ObjectTypeMismatch );
}

Oop* ExternalBufferPrimitives::StructureIsNull( Oop* const sp, primargcount_t argCount )
{
	StructureOte* oteStruct = FromOop<StructureOte*>( *sp );

	BytesOte* oteContents = oteStruct->m_location->m_contents;
	if( !IsIntegerObject( oteContents ) ) {
		if( oteContents->IsBytes() ) {
			// Expecting a ByteArray of ExternalAddress, but we don't check this
			BehaviorOte* oteContentsClass = oteContents->m_oteClass;

			if( oteContentsClass->m_location->IsIndirect() ) {
				*sp = ToOop( ExternalAddress::Value( reinterpret_cast<AddressOte*>( oteContents ) ) == nullptr ? Pointers.True : Pointers.False );
				return sp;
			} else {
				// Not an indirection object, can't be null
				*sp = ToOop( Pointers.False );
				return sp;
			}
		} else {
			// Could be nil
			if( oteContents->IsNil() ) {
				*sp = ToOop( Pointers.True );
				return sp;
			} else {
				// Some other pointer object, which is not valid
				return Primitive::Failure( _PrimitiveFailureCode::ObjectTypeMismatch );
			}
		}
	} else {
		// Old assembler primitive allowed first inst var to be a SmallInteger and returned true if zero
		*sp = ToOop( ToOop( oteContents ) == ZeroPointer ? Pointers.True : Pointers.False );
		return sp;
	}
}

Oop* ExternalBufferPrimitives::UInt32AtOffsetPut( Oop* const sp, primargcount_t argCount )
{
	BytesOte* oteReceiver = FromOop<BytesOte*>( *( sp - 2 ) );
	Oop oopOffset = *( sp - 1 );

	if( IsIntegerObject( oopOffset ) ) {
		const ptrdiff_t size = oteReceiver->BytesSizeForUpdate();
		SmallInteger offset = IntegerValueOf( oopOffset );
		if( offset >= 0 && static_cast<ptrdiff_t>( offset + sizeof( uint32_t ) ) <= size ) {
			// Store into byte object
			Oop oopValue = *sp;
			uint32_t* pBuf = reinterpret_cast<uint32_t*>( oteReceiver->m_location->m_fields + offset );
			if( IsIntegerObject( oopValue ) ) {
				const SmallInteger newValue = IntegerValueOf( oopValue );
				if( !FitsIn32Bits( newValue ) )
					return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
				*pBuf = static_cast<uint32_t>( newValue );
				*( sp - 2 ) = oopValue;
				return sp - 2;
			} else {
				// Not a SmallInteger value to store - can still store some 4/8 byte objects though

				QuadsOte* oteValue = FromOop<QuadsOte*>( oopValue );
				uint32_t* valueFields = oteValue->m_location->m_fields;
				if( oteValue->IsBytes() ) {
					size_t argSize = oteValue->BytesSize();

					// The primitive has traditionally been lenient and accepts any 4 byte object, or any 8 byte object
					// where the top 32-bits are zero. This is to allow positive argeIntegers in the interval [0x7FFFFFFF, 0xFFFFFFFF]
					// to be passed as the argument
					if( argSize == sizeof( uint32_t ) || ( argSize == sizeof( uint64_t ) && valueFields[ 1 ] == 0 ) ) {
						*pBuf = valueFields[ 0 ];
						*( sp - 2 ) = oopValue;
						return sp - 2;
					}
				}

				return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
			}
		} else {
			// Index is not within bounds
			return Primitive::Failure( size < 0 ? _PrimitiveFailureCode::AccessViolation : _PrimitiveFailureCode::OutOfBounds );
		}
	} else {
		// Index not a smallinteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

Oop* ExternalBufferPrimitives::IndirectUInt32AtOffsetPut( Oop* const sp, primargcount_t argCount )
{
	AddressOte* oteReceiver = FromOop<AddressOte*>( *( sp - 2 ) );
	Oop oopOffset = *( sp - 1 );

	if( IsIntegerObject( oopOffset ) ) {
		// When storing into a buffer through a pointer, any offset is allowed. Note that this is unsafe, just like manipulating memory
		// through pointers in C/C++.

		SmallInteger offset = IntegerValueOf( oopOffset );
		// Store into byte object
		Oop oopValue = *sp;
		uint32_t* pBuf = reinterpret_cast<uint32_t*>( static_cast<uint8_t*>( ExternalAddress::Value( oteReceiver ) ) + offset );
		if( IsIntegerObject( oopValue ) ) {
			const SmallInteger newValue = IntegerValueOf( oopValue );
			if( !FitsIn32Bits( newValue ) )
				return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
			*pBuf = static_cast<uint32_t>( newValue );
			*( sp - 2 ) = oopValue;
			return sp - 2;
		} else {
			// Not a SmallInteger value to store - can still store some 4/8 byte objects though

			QuadsOte* oteValue = FromOop<QuadsOte*>( oopValue );
			uint32_t* valueFields = oteValue->m_location->m_fields;
			if( oteValue->IsBytes() ) {
				size_t argSize = oteValue->BytesSize();

				// The primitive has traditionally been lenient and accepts any 4 byte object, or any 8 byte object
				// where the top 32-bits are zero. This is to allow positive argeIntegers in the interval [0x7FFFFFFF, 0xFFFFFFFF]
				// to be passed as the argument
				if( argSize == sizeof( uint32_t ) || ( argSize == sizeof( uint64_t ) && valueFields[ 1 ] == 0 ) ) {
					*pBuf = valueFields[ 0 ];
					*( sp - 2 ) = oopValue;
					return sp - 2;
				}
			}

			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
		}
	} else {
		// Index not a smallinteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

Oop* ExternalBufferPrimitives::Int32AtOffsetPut( Oop* const sp, primargcount_t )
{
	BytesOte* oteReceiver = FromOop<BytesOte*>( *( sp - 2 ) );
	Oop oopOffset = *( sp - 1 );

	if( IsIntegerObject( oopOffset ) ) {
		const ptrdiff_t size = oteReceiver->BytesSizeForUpdate();
		SmallInteger offset = IntegerValueOf( oopOffset );
		if( offset >= 0 && static_cast<ptrdiff_t>( offset + sizeof( int32_t ) ) <= size ) {
			// Store into byte object
			Oop oopValue = *sp;
			int32_t* pBuf = reinterpret_cast<int32_t*>( oteReceiver->m_location->m_fields + offset );
			if( IsIntegerObject( oopValue ) ) {
				const SmallInteger newValue = IntegerValueOf( oopValue );
				if( newValue != static_cast<int32_t>( newValue ) )
					return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
				*pBuf = static_cast<int32_t>( newValue );
				*( sp - 2 ) = oopValue;
				return sp - 2;
			} else {
				// Not a SmallInteger value to store - can still store 4-byte objects though

				QuadsOte* oteValue = FromOop<QuadsOte*>( oopValue );
				int32_t* pValue = reinterpret_cast<int32_t*>( oteValue->m_location->m_fields );
				if( oteValue->IsBytes() ) {
					size_t argSize = oteValue->BytesSize();

					// The primitive has traditionally been lenient and accepts any 4 byte object
					if( argSize == sizeof( int32_t ) ) {
						*pBuf = *pValue;
						*( sp - 2 ) = oopValue;
						return sp - 2;
					}
				}

				return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
			}
		} else {
			// Index is not within bounds
			return Primitive::Failure( size < 0 ? _PrimitiveFailureCode::AccessViolation : _PrimitiveFailureCode::OutOfBounds );
		}
	} else {
		// Index not a smallinteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

Oop* ExternalBufferPrimitives::IndirectInt32AtOffsetPut( Oop* const sp, primargcount_t argCount )
{
	AddressOte* oteReceiver = FromOop<AddressOte*>( *( sp - 2 ) );
	Oop oopOffset = *( sp - 1 );

	if( IsIntegerObject( oopOffset ) ) {
		// When storing into a buffer through a pointer, any offset is allowed. Note that this is unsafe, just like manipulating memory
		// through pointers in C/C++.

		SmallInteger offset = IntegerValueOf( oopOffset );
		// Store into byte object
		Oop oopValue = *sp;
		int32_t* pBuf = reinterpret_cast<int32_t*>( static_cast<uint8_t*>( ExternalAddress::Value( oteReceiver ) ) + offset );
		if( IsIntegerObject( oopValue ) ) {
			const SmallInteger newValue = IntegerValueOf( oopValue );
			if( newValue != static_cast<int32_t>( newValue ) )
				return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
			*pBuf = static_cast<int32_t>( newValue );
			*( sp - 2 ) = oopValue;
			return sp - 2;
		} else {
			// Not a SmallInteger value to store - can still store 4-byte objects though

			QuadsOte* oteValue = FromOop<QuadsOte*>( oopValue );
			int32_t* pValue = reinterpret_cast<int32_t*>( oteValue->m_location->m_fields );
			if( oteValue->IsBytes() ) {
				size_t argSize = oteValue->BytesSize();

				// The primitive has traditionally been lenient and accepts any 4 byte object
				if( argSize == sizeof( int32_t ) ) {
					*pBuf = *pValue;
					*( sp - 2 ) = oopValue;
					return sp - 2;
				}
			}

			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
		}
	} else {
		// Index not a smallinteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

///////////////////////////////////////////////////////////////////////////////
// Pointer-sized integers

// The bits to store for a pointer-sized integer, or false if the value can't
// be stored: a SmallInteger, a LargeInteger in range (from the smallest
// signed value to the largest unsigned one, or signed only if isSigned), or
// any other byte object of 4 bytes (zero extended) or 8 bytes.
static bool PointerSizedValue( Oop oopValue, bool isSigned, uintptr_t& bits )
{
	if( IsIntegerObject( oopValue ) ) {
		bits = static_cast<uintptr_t>( static_cast<intptr_t>( IntegerValueOf( oopValue ) ) );
		return true;
	}

	QuadsOte* oteValue = FromOop<QuadsOte*>( oopValue );
	if( !oteValue->IsBytes() ) {
		return false;
	}

	const uint32_t* limbs = oteValue->m_location->m_fields;
	const size_t size = oteValue->BytesSize();
	const bool isLargeInteger = oteValue->m_oteClass == Pointers.ClassLargeInteger;
	switch( size ) {
	case sizeof( uint32_t ):
		bits = isLargeInteger
				   ? static_cast<uintptr_t>( static_cast<intptr_t>( static_cast<int32_t>( limbs[ 0 ] ) ) )
				   : limbs[ 0 ];
		return true;

	case sizeof( uint64_t ):
		bits = static_cast<uintptr_t>( limbs[ 1 ] ) << 32 | limbs[ 0 ];
		return true;

	case 3 * sizeof( uint32_t ):
		// A positive LargeInteger with the top bit of its low 64 set
		if( isLargeInteger && !isSigned && limbs[ 2 ] == 0 ) {
			bits = static_cast<uintptr_t>( limbs[ 1 ] ) << 32 | limbs[ 0 ];
			return true;
		}
		return false;

	default:
		return false;
	}
}

// Stores the value at sp into the receiver's bytes at the offset below it
static Oop* PointerSizedAtOffsetPut( Oop* const sp, bool isSigned )
{
	BytesOte* oteReceiver = FromOop<BytesOte*>( *( sp - 2 ) );
	Oop oopOffset = *( sp - 1 );
	if( !IsIntegerObject( oopOffset ) ) {
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}

	const ptrdiff_t size = oteReceiver->BytesSizeForUpdate();
	SmallInteger offset = IntegerValueOf( oopOffset );
	if( offset < 0 || static_cast<ptrdiff_t>( offset + sizeof( uintptr_t ) ) > size ) {
		return Primitive::Failure( size < 0 ? _PrimitiveFailureCode::AccessViolation : _PrimitiveFailureCode::OutOfBounds );
	}

	uintptr_t bits;
	if( !PointerSizedValue( *sp, isSigned, bits ) ) {
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
	}

	std::memcpy( oteReceiver->m_location->m_fields + offset, &bits, sizeof( bits ) );
	*( sp - 2 ) = *sp;
	return sp - 2;
}

// Stores the value at sp into the memory the receiver points at, at the offset
// below it. Any offset is allowed, as with a pointer in C++.
static Oop* IndirectPointerSizedAtOffsetPut( Oop* const sp, bool isSigned )
{
	AddressOte* oteReceiver = FromOop<AddressOte*>( *( sp - 2 ) );
	Oop oopOffset = *( sp - 1 );
	if( !IsIntegerObject( oopOffset ) ) {
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}

	uintptr_t bits;
	if( !PointerSizedValue( *sp, isSigned, bits ) ) {
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
	}

	uint8_t* pBuf = static_cast<uint8_t*>( ExternalAddress::Value( oteReceiver ) ) + IntegerValueOf( oopOffset );
	std::memcpy( pBuf, &bits, sizeof( bits ) );
	*( sp - 2 ) = *sp;
	return sp - 2;
}

Oop* ExternalBufferPrimitives::UIntPtrAtOffsetPut( Oop* const sp, primargcount_t )
{
	return PointerSizedAtOffsetPut( sp, false );
}

Oop* ExternalBufferPrimitives::IntPtrAtOffsetPut( Oop* const sp, primargcount_t )
{
	return PointerSizedAtOffsetPut( sp, true );
}

Oop* ExternalBufferPrimitives::IndirectUIntPtrAtOffsetPut( Oop* const sp, primargcount_t )
{
	return IndirectPointerSizedAtOffsetPut( sp, false );
}

Oop* ExternalBufferPrimitives::IndirectIntPtrAtOffsetPut( Oop* const sp, primargcount_t )
{
	return IndirectPointerSizedAtOffsetPut( sp, true );
}

///////////////////////////////////////////////////////////////////////////////
// Primitive templates
//
// The primitive table holds the instantiations listed at the end of this
// file. Its entries are only called through the table, so the bodies don't
// need to be visible there.

template <typename T, auto Store>
Oop* ExternalBufferPrimitives::IndirectIntegerAtOffset( Oop* const sp, primargcount_t )
{
	Oop oopOffset = *sp;
	if( IsIntegerObject( oopOffset ) ) {
		SmallInteger offset = IntegerValueOf( oopOffset );

		AddressOte* oteReceiver = FromOop<AddressOte*>( *( sp - 1 ) );
		uint8_t* pBytes = static_cast<uint8_t*>( ExternalAddress::Value( oteReceiver ) );

		T value = *reinterpret_cast<T*>( pBytes + offset );
		Store( sp - 1, value );
		return sp - 1;
	} else {
		// Index not a smallinteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

template <typename T, auto Store>
Oop* ExternalBufferPrimitives::IntegerAtOffset( Oop* const sp, primargcount_t )
{
	Oop oopOffset = *sp;
	if( IsIntegerObject( oopOffset ) ) {
		SmallInteger offset = IntegerValueOf( oopOffset );

		BytesOte* oteReceiver = FromOop<BytesOte*>( *( sp - 1 ) );
		const size_t size = oteReceiver->BytesSize();

		if( offset >= 0 && static_cast<size_t>( offset ) + sizeof( T ) <= size ) {
			T value = *reinterpret_cast<T*>( oteReceiver->m_location->m_fields + offset );
			Store( sp - 1, value );
			return sp - 1;
		} else {
			// Out of bounds
			return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
		}
	} else {
		// Index not a smallinteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

template <typename T, SmallInteger MinVal, SmallInteger MaxVal>
Oop* ExternalBufferPrimitives::IntegerAtOffsetPut( Oop* const sp, primargcount_t )
{
	BytesOte* oteReceiver = FromOop<BytesOte*>( *( sp - 2 ) );
	Oop oopOffset = *( sp - 1 );

	if( IsIntegerObject( oopOffset ) ) {
		const ptrdiff_t size = oteReceiver->BytesSizeForUpdate();
		SmallInteger offset = IntegerValueOf( oopOffset );
		if( offset >= 0 && offset + static_cast<ptrdiff_t>( sizeof( T ) ) <= size ) {
			// Store into byte object
			Oop oopValue = *sp;
			T* pBuf = reinterpret_cast<T*>( oteReceiver->m_location->m_fields + offset );
			if( IsIntegerObject( oopValue ) ) {
				SmallInteger newValue = IntegerValueOf( oopValue );
				if( newValue >= MinVal && newValue <= MaxVal ) {
					*pBuf = static_cast<T>( newValue );
					*( sp - 2 ) = oopValue;
					return sp - 2;
				} else {
					return Primitive::Failure( _PrimitiveFailureCode::IntegerOutOfRange );
				}
			} else {
				// Value is not a SmallInteger
				return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
			}
		} else {
			// Index is not within bounds
			return Primitive::Failure( size < 0 ? _PrimitiveFailureCode::AccessViolation : _PrimitiveFailureCode::OutOfBounds );
		}
	} else {
		// Index not a smallinteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

template <typename T, SmallInteger MinVal, SmallInteger MaxVal>
Oop* ExternalBufferPrimitives::IndirectIntegerAtOffsetPut( Oop* const sp, primargcount_t )
{
	AddressOte* oteReceiver = FromOop<AddressOte*>( *( sp - 2 ) );
	Oop oopOffset = *( sp - 1 );

	if( IsIntegerObject( oopOffset ) ) {
		const ptrdiff_t size = oteReceiver->BytesSizeForUpdate();
		SmallInteger offset = IntegerValueOf( oopOffset );
		// Store into byte object
		Oop oopValue = *sp;
		T* pBuf = reinterpret_cast<T*>( static_cast<uint8_t*>( ExternalAddress::Value( oteReceiver ) ) + offset );
		if( IsIntegerObject( oopValue ) ) {
			SmallInteger newValue = IntegerValueOf( oopValue );
			if( newValue >= MinVal && newValue <= MaxVal ) {
				*pBuf = static_cast<T>( newValue );
				*( sp - 2 ) = oopValue;
				return sp - 2;
			} else {
				return Primitive::Failure( _PrimitiveFailureCode::IntegerOutOfRange );
			}
		} else {
			// Value is not a SmallInteger
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
		}
	} else {
		// Index not a smallinteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

///////////////////////////////////////////////////////////////////////////////
// Primitives for external buffer manipulation of floats/doubles
//
// The receivers of these primitives must be byte objects, else they will fail
// Note also that they work off the byte offset (zero based), rather than being
// 1 based like the Smalltalk #at:/#at:put: primitives.
//
// Remember, Smalltalk floats are double precision
// Single and Double precision versions of the accessor primitives are exactly
// the same, except that a different cast is used
//
// Unlike some other accessor primitives, these also work for indirection objects
// (e.g. ExternalAddress).
//

template <typename T>
Oop* ExternalBufferPrimitives::FloatAtOffsetPut( Oop* const sp, primargcount_t )
{
	Oop integerPointer = *( sp - 1 );
	if( IsIntegerObject( integerPointer ) ) {
		double fValue;
		Oop valuePointer = *sp;
		if( IsIntegerObject( valuePointer ) ) {
			fValue = static_cast<double>( IntegerValueOf( valuePointer ) );
		} else {
			if( ObjectMemory::FetchClassOf( valuePointer ) != Pointers.ClassFloat )
				return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
			FloatOte* oteValue = FromOop<FloatOte*>( valuePointer );
			fValue = oteValue->m_location->m_fValue;
		}

		SmallInteger offset = IntegerValueOf( integerPointer );

		Ote* receiver = FromOop<Ote*>( *( sp - 2 ) );
		ASSERT( !IsIntegerObject( receiver ) );
		ASSERT( receiver->IsBytes() );

		// All entry conditions passed, proceed to copy floating point value into buffer

		Behavior* behavior = receiver->m_oteClass->m_location;
		if( behavior->IsIndirect() ) {
			T* pBuf = reinterpret_cast<T*>( static_cast<uint8_t*>( ExternalAddress::Value( reinterpret_cast<AddressOte*>( receiver ) ) ) + offset );
			*pBuf = static_cast<T>( fValue );
			*( sp - 2 ) = valuePointer;
			return sp - 2;
		} else {
			BytesOte* oteBytes = reinterpret_cast<BytesOte*>( receiver );

			// We can check that the offset is in bounds
			ptrdiff_t size = oteBytes->BytesSizeForUpdate();
			if( offset >= 0 && offset + static_cast<ptrdiff_t>( sizeof( T ) ) <= size ) {
				T* pBuf = reinterpret_cast<T*>( oteBytes->m_location->m_fields + offset );
				*pBuf = static_cast<T>( fValue );
				*( sp - 2 ) = valuePointer;
				return sp - 2;
			} else {
				return Primitive::Failure( size < 0 ? _PrimitiveFailureCode::AccessViolation : _PrimitiveFailureCode::OutOfBounds );
			}
		}
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Offset not a SmallInteger
	}
}

template <typename T>
Oop* ExternalBufferPrimitives::FloatAtOffset( Oop* const sp, primargcount_t )
{
	Oop integerPointer = *sp;
	if( IsIntegerObject( integerPointer ) ) {
		SmallInteger offset = IntegerValueOf( integerPointer );
		Ote* receiver = FromOop<Ote*>( *( sp - 1 ) );

		ASSERT( !IsIntegerObject( receiver ) );
		ASSERT( receiver->IsBytes() );

		T* pValue;
		Behavior* behavior = receiver->m_oteClass->m_location;
		if( behavior->IsIndirect() ) {
			pValue = reinterpret_cast<T*>( static_cast<uint8_t*>( ExternalAddress::Value( receiver ) ) + offset );
		} else {
			BytesOte* oteBytes = reinterpret_cast<BytesOte*>( receiver );

			// We can check that the offset is in bounds
			if( offset >= 0 && static_cast<size_t>( offset ) + sizeof( T ) <= oteBytes->BytesSize() )
				pValue = reinterpret_cast<T*>( oteBytes->m_location->m_fields + offset );
			else
				return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds
		}

		FloatOte* oteResult = Float::New( *pValue );
		*( sp - 1 ) = ToOop( oteResult );
		ZeroCountTable::Add( (Ote*) oteResult );
		return sp - 1;
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Index not an integer
	}
}

///////////////////////////////////////////////////////////////////////////////
// ByteArray>>#longDoubleAtOffset:
//
// Float arithmetic doesn't need /fp:precise here, as the result is stored in
// a Float at once.

#pragma float_control( push )
#pragma float_control( precise, off )

// Raise the floating-point invalid-operation exception, as the x87 FLD does for an invalid encoding, and answer the
// default NaN it gives when that exception is masked. The exception comes from converting a signalling NaN from double
// to float, so (like FLD's) it's reported as an invalid conversion. The volatiles keep the compiler (float_control
// precise is off here) from dropping the conversion.
static inline double InvalidLongDouble()
{
	volatile double signallingNaN = std::numeric_limits<double>::signaling_NaN();
	volatile float invalid = static_cast<float>( signallingNaN );
	(void) invalid;
	return -std::numeric_limits<double>::quiet_NaN(); // The x87 default NaN has the sign bit set
}

// Answer the double nearest to the 80-bit x87 extended-precision value at bytes (64-bit significand with an explicit
// integer bit, then the sign and the 15-bit exponent), as the x87 FLD and FSTP instructions would. It overflows to an
// infinity and underflows to a denormal or zero. Encodings the x87 rejects (unnormals, pseudo-infinities, pseudo-NaNs,
// signalling NaNs) raise the invalid-operation floating-point exception, as FLD does.
static inline double LongDoubleToDouble( const uint8_t* bytes )
{
	uint64_t significand;
	uint16_t signAndExponent;
	memcpy( &significand, bytes, sizeof( significand ) );
	memcpy( &signAndExponent, bytes + sizeof( significand ), sizeof( signAndExponent ) );
	const bool negative = ( signAndExponent & 0x8000 ) != 0;
	const int exponent = signAndExponent & 0x7FFF;
	const bool integerBit = ( significand >> 63 ) != 0;

	if( exponent == 0x7FFF ) {
		// Infinities and NaNs. Without the integer bit they're pseudo-infinities or pseudo-NaNs, which are invalid.
		if( !integerBit )
			return InvalidLongDouble();
		const uint64_t fraction = significand & 0x7FFFFFFFFFFFFFFFull;
		if( fraction == 0 )
			return negative ? -std::numeric_limits<double>::infinity() : std::numeric_limits<double>::infinity();
		if( ( significand & 0x4000000000000000ull ) == 0 )
			InvalidLongDouble(); // Signalling NaN: raise the invalid operation, then answer it quietened, as FLD does
		// Keep the sign and the top 52 fraction bits (the payload), and set the quiet bit
		const uint64_t bits = ( negative ? 0x8000000000000000ull : 0 ) | 0x7FF8000000000000ull | ( fraction >> 11 );
		double nan;
		memcpy( &nan, &bits, sizeof( nan ) );
		return nan;
	}

	// Finite values. A non-zero exponent without the integer bit is an unnormal, which is invalid. An exponent of 0 is
	// a denormal (or zero), which has the same scale as an exponent of 1.
	if( exponent != 0 && !integerBit )
		return InvalidLongDouble();

	// value = significand * 2^(exponent - 16383 - 63). The conversion of the significand rounds it to 53 bits, and ldexp
	// scales exactly, rounding once more only if the result is a denormal.
	const double result = std::ldexp( static_cast<double>( significand ), ( exponent == 0 ? 1 : exponent ) - 16383 - 63 );
	return negative ? -result : result;
}

Oop* ExternalBufferPrimitives::LongDoubleAtOffset( Oop* const sp, primargcount_t )
{
	Oop integerPointer = *sp;
	if( !IsIntegerObject( integerPointer ) ) {
		Ote* oteArg = FromOop<Ote*>( integerPointer );
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Index not an integer
	}

	SmallInteger offset = IntegerValueOf( integerPointer );
	Ote* receiver = FromOop<Ote*>( *( sp - 1 ) );

	ASSERT( !IsIntegerObject( receiver ) );
	ASSERT( receiver->IsBytes() );

	// Its a byte object, so its simpler (no ref counting and no fixed fields)
	double fValue;
	Behavior* behavior = receiver->m_oteClass->m_location;
	const uint8_t* pLongDbl;
	if( behavior->IsIndirect() ) {
		pLongDbl = static_cast<uint8_t*>( ExternalAddress::Value( receiver ) ) + offset;
	} else {
		BytesOte* oteBytes = reinterpret_cast<BytesOte*>( receiver );

		// We can check that the offset is in bounds (an 80-bit float is 10 bytes)
		if( offset < 0 || static_cast<size_t>( offset ) + 10 > oteBytes->BytesSize() )
			return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out of bounds

		VariantByteObject* bytes = oteBytes->m_location;
		pLongDbl = &( bytes->m_fields[ offset ] );
	}

	// VC++ has no 80-bit float type (its long double is the same as double), so the conversion is done by hand
	fValue = LongDoubleToDouble( pLongDbl );

	FloatOte* oteResult = Float::New( fValue );
	*( sp - 1 ) = ToOop( oteResult );
	ZeroCountTable::Add( (Ote*) oteResult );
	return sp - 1;
}

#pragma float_control( pop )

///////////////////////////////////////////////////////////////////////////////
// The instantiations in the primitive table

template Oop* ExternalBufferPrimitives::IntegerAtOffset<uint16_t, StackResult::SmallValue>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IntegerAtOffset<int16_t, StackResult::SmallValue>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IntegerAtOffset<uint32_t, StackResult::SmallValue>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IntegerAtOffset<int32_t, StackResult::SmallValue>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IntegerAtOffset<uintptr_t, StackResult::UIntPtr>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IntegerAtOffset<intptr_t, StackResult::IntPtr>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IntegerAtOffset<uint64_t, StackResult::Unsigned64>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IntegerAtOffset<int64_t, StackResult::Signed64>( Oop* const, primargcount_t );

template Oop* ExternalBufferPrimitives::IndirectIntegerAtOffset<uint8_t, StackResult::SmallValue>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IndirectIntegerAtOffset<uint16_t, StackResult::SmallValue>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IndirectIntegerAtOffset<int16_t, StackResult::SmallValue>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IndirectIntegerAtOffset<uint32_t, StackResult::SmallValue>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IndirectIntegerAtOffset<int32_t, StackResult::SmallValue>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IndirectIntegerAtOffset<uintptr_t, StackResult::UIntPtr>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IndirectIntegerAtOffset<intptr_t, StackResult::IntPtr>( Oop* const, primargcount_t );

template Oop* ExternalBufferPrimitives::IntegerAtOffsetPut<uint16_t, 0x0, 0xffff>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IntegerAtOffsetPut<int16_t, -0x8000, 0x7fff>( Oop* const, primargcount_t );

template Oop* ExternalBufferPrimitives::IndirectIntegerAtOffsetPut<uint8_t, 0, 255>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IndirectIntegerAtOffsetPut<uint16_t, 0, 0xffff>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::IndirectIntegerAtOffsetPut<int16_t, -0x8000, 0x7fff>( Oop* const, primargcount_t );

template Oop* ExternalBufferPrimitives::FloatAtOffset<double>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::FloatAtOffset<float>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::FloatAtOffsetPut<double>( Oop* const, primargcount_t );
template Oop* ExternalBufferPrimitives::FloatAtOffsetPut<float>( Oop* const, primargcount_t );
