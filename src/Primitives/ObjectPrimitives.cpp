/******************************************************************************

	File: ObjectPrimitives.cpp

	Description:

	The primitives that work on any object (class ObjectPrimitives).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "ObjectTable.h"
#include "Interpreter.h"
#include "ObjectPrimitives.h"

// Smalltalk classes
#include "StBehavior.h"
#include "StProcess.h"

using namespace St;

Oop* ObjectPrimitives::Class( Oop* const sp, primargcount_t )
{
	Oop receiver = *sp;
	*sp = ToOop( !IsIntegerObject( receiver )
									 ? FromOop<Ote*>( receiver )->m_oteClass
									 : Pointers.ClassSmallInteger );
	return sp;
}

Oop* ObjectPrimitives::Identical( Oop* const sp, primargcount_t )
{
	Oop receiver = *( sp - 1 );
	Oop arg = *sp;
	*( sp - 1 ) = ToOop( arg == receiver ? Pointers.True : Pointers.False );
	return sp - 1;
}

// Primitive to speed up #isKindOf: (so we don't have to implement too many #isXXXXX methods,
// which are nasty, requiring a change to Object for each).
Oop* ObjectPrimitives::IsKindOf( Oop* const sp, primargcount_t )
{
	Oop arg = *sp;
	// Nothing can be a kind of SmallInteger instance
	if( !IsIntegerObject( arg ) ) {
		BehaviorOte* oteArg = FromOop<BehaviorOte*>( arg );
		Oop receiver = *( sp - 1 );
		BehaviorOte* oteClass = !IsIntegerObject( receiver )
									? FromOop<Ote*>( receiver )->m_oteClass
									: Pointers.ClassSmallInteger;
		while( oteClass != oteArg ) {
			if( reinterpret_cast<Ote*>( oteClass ) == Pointers.Nil ) {
				*( sp - 1 ) = ToOop( Pointers.False );
				return sp - 1;
			}
			oteClass = oteClass->m_location->m_superclass;
		};

		*( sp - 1 ) = ToOop( Pointers.True );
		return sp - 1;
	}

	*( sp - 1 ) = ToOop( Pointers.False );
	return sp - 1;
}

// This primitive is unusual(like primitiveClass) in that it cannot fail
// Essentially same code as shortSpecialSendBasicSize
Oop* ObjectPrimitives::Size( Oop* const sp, primargcount_t )
{
	// The primitive assumes it is never called for SmallIntegers.
	Ote* oteReceiver = FromOop<Ote*>( *sp );
	size_t bytesSize = oteReceiver->Size();
	if( oteReceiver->m_flags.pointer ) {
		InstanceSpecification instSpec = oteReceiver->m_oteClass->m_location->m_instanceSpec;
		// The compiler generates poor code here if we access the InstanceSpecification::fixedFields bit field directly
		// so we do the bit manipulations directly to guide the compiler into generating more efficient asm.
		// This does mean we are using internal knowledge here that the fixedFields bitfield is left-shifted 1, and that
		// SmallIntegers are also left-shifted 1 with the bottom bit set
		Oop value = static_cast<Oop>( ( bytesSize / ( sizeof( Oop ) / 2 ) - ( instSpec.value & InstanceSpecification::FixedFieldsMask ) ) | 1 );
		*sp = value;
		return sp;
	} else {
		size_t shift = static_cast<size_t>( ObjectMemory::GetBytesElementSize( reinterpret_cast<BytesOte*>( oteReceiver ) ) );
		*sp = IntegerObjectOf( bytesSize >> shift );

		return sp;
	}
}

Oop* ObjectPrimitives::BasicAt( Oop* const sp, const primargcount_t argCount )
{
	Oop* newSp = sp - argCount;
	Ote* oteReceiver = FromOop<Ote*>( *newSp );
	Oop oopIndex = *( newSp + 1 );

	if( IsIntegerObject( oopIndex ) ) {
		SmallInteger index = IntegerValueOf( oopIndex ) - 1;
		if( oteReceiver->m_flags.pointer ) {
			size_t size = oteReceiver->PointersSize();
			const auto fixedFields = oteReceiver->m_oteClass->m_location->FixedFields();
			VariantObject* pointerObj = reinterpret_cast<PointersOte*>( oteReceiver )->m_location;

			if( index >= 0 && static_cast<size_t>( index ) + fixedFields < size ) {
				Oop field = pointerObj->m_fields[ index + fixedFields ];
				*newSp = field;
				return newSp;
			} else {
				// Out of bounds
				return Primitive::Failure( oteReceiver->m_oteClass->m_location->IsIndexable() ? _PrimitiveFailureCode::OutOfBounds : _PrimitiveFailureCode::ObjectTypeMismatch );
			}
		} else {
			switch( ObjectMemory::GetBytesElementSize( reinterpret_cast<BytesOte*>( oteReceiver ) ) ) {
			case ByteElementSize::Bytes:
				if( static_cast<size_t>( index ) < oteReceiver->BytesSize() ) {
					uint8_t value = reinterpret_cast<BytesOte*>( oteReceiver )->m_location->m_fields[ index ];
					*newSp = IntegerObjectOf( value );
					return newSp;
				}
				break;

			case ByteElementSize::Words:
				if( static_cast<size_t>( index ) < ( oteReceiver->BytesSize() / 2 ) ) {
					uint16_t value = reinterpret_cast<WordsOte*>( oteReceiver )->m_location->m_fields[ index ];
					*newSp = IntegerObjectOf( value );
					return newSp;
				}
				break;

			case ByteElementSize::Quads:
				if( static_cast<size_t>( index ) < ( oteReceiver->BytesSize() / 4 ) ) {
					uint32_t value = reinterpret_cast<QuadsOte*>( oteReceiver )->m_location->m_fields[ index ];
					*newSp = IntegerObjectOf( value );
					return newSp;
				}
				break;

			default:
				__assume( false );
				return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
			}

			// Out of bounds
			return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
		}
	} else {
		// Index not a smallinteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

Oop* ObjectPrimitives::BasicAtPut( Oop* const sp, primargcount_t )
{
	Oop* const newSp = sp - 2;
	Ote* oteReceiver = FromOop<Ote*>( *newSp );
	Oop oopIndex = *( sp - 1 );

	if( IsIntegerObject( oopIndex ) ) {
		SmallInteger index = IntegerValueOf( oopIndex ) - 1;
		if( index >= 0 ) {
			if( oteReceiver->m_flags.pointer ) {
				// Store into pointer object

				const auto size = oteReceiver->PointersSizeForUpdate();
				const auto fixedFields = oteReceiver->m_oteClass->m_location->FixedFields();
				VariantObject* pointerObj = reinterpret_cast<PointersOte*>( oteReceiver )->m_location;

				if( index + fixedFields < size ) {
					Oop newValue = *sp;
					ObjectMemory::CountUp( newValue );
					Oop oldValue = pointerObj->m_fields[ index + fixedFields ];
					pointerObj->m_fields[ index + fixedFields ] = newValue;
					ObjectMemory::CountDown( oldValue );
					*newSp = newValue;
					return newSp;
				} else {
					// Out of bounds, not indexable, or immutable
					return Primitive::Failure( size < 0
												 ? _PrimitiveFailureCode::AccessViolation
											 : oteReceiver->m_oteClass->m_location->IsIndexable()
												 ? _PrimitiveFailureCode::OutOfBounds
												 : _PrimitiveFailureCode::ObjectTypeMismatch );
				}
			} else {
				// Store into byte object

				Oop oopValue = *sp;
				if( IsIntegerObject( oopValue ) ) {
					const SmallUinteger newValue = IntegerValueOf( oopValue );
					const auto size = oteReceiver->BytesSizeForUpdate();

					switch( ObjectMemory::GetBytesElementSize( reinterpret_cast<BytesOte*>( oteReceiver ) ) ) {
					case ByteElementSize::Bytes:
						if( newValue <= UINT8_MAX ) {
							if( index < size ) {
								reinterpret_cast<BytesOte*>( oteReceiver )->m_location->m_fields[ index ] = static_cast<uint8_t>( newValue );
								*newSp = oopValue;
								return newSp;
							} else {
								return Primitive::Failure( size < 0 ? _PrimitiveFailureCode::AccessViolation : _PrimitiveFailureCode::OutOfBounds );
							}
						} else
							return Primitive::Failure( _PrimitiveFailureCode::IntegerOutOfRange );

					case ByteElementSize::Words:
						if( newValue <= UINT16_MAX ) {
							if( index < ( size / 2 ) ) {
								reinterpret_cast<WordsOte*>( oteReceiver )->m_location->m_fields[ index ] = static_cast<uint16_t>( newValue );
								*newSp = oopValue;
								return newSp;
							} else {
								return Primitive::Failure( size < 0 ? _PrimitiveFailureCode::AccessViolation : _PrimitiveFailureCode::OutOfBounds );
							}
						} else
							return Primitive::Failure( _PrimitiveFailureCode::IntegerOutOfRange );

					case ByteElementSize::Quads:
						if( !FitsIn32Bits( IntegerValueOf( oopValue ) ) )
							return Primitive::Failure( _PrimitiveFailureCode::IntegerOutOfRange );
						if( index < ( size / 4 ) ) {
							reinterpret_cast<QuadsOte*>( oteReceiver )->m_location->m_fields[ index ] = static_cast<uint32_t>( newValue );
							*newSp = oopValue;
							return newSp;
						} else {
							return Primitive::Failure( size < 0 ? _PrimitiveFailureCode::AccessViolation : _PrimitiveFailureCode::OutOfBounds );
						}

					default:
						__assume( false );
						// Invalid encoding length
						return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
					}
				}
				// Not a SmallInteger value to store
				return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
			}
		}
		// Index is not a positive SmallInteger
		return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
	}
	// Index not a smallinteger
	return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
}

Oop* ObjectPrimitives::InstVarAt( Oop* const sp, primargcount_t )
{
	Oop* const newSp = sp - 1;
	Oop oopIndex = *sp;
	Ote* oteReceiver = FromOop<Ote*>( *newSp );

	if( IsIntegerObject( oopIndex ) ) {
		SmallInteger index = IntegerValueOf( oopIndex ) - 1;
		if( oteReceiver->m_flags.pointer ) {
			size_t size = oteReceiver->PointersSize();
			VariantObject* pointerObj = reinterpret_cast<PointersOte*>( oteReceiver )->m_location;

			if( static_cast<size_t>( index ) < size ) {
				Oop field = pointerObj->m_fields[ index ];
				*newSp = field;
				return newSp;
			}
			// Out of bounds
			return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
		} else {
			switch( ObjectMemory::GetBytesElementSize( reinterpret_cast<BytesOte*>( oteReceiver ) ) ) {
			case ByteElementSize::Bytes:
				if( static_cast<size_t>( index ) < oteReceiver->BytesSize() ) {
					uint8_t value = reinterpret_cast<BytesOte*>( oteReceiver )->m_location->m_fields[ index ];
					*newSp = IntegerObjectOf( value );
					return newSp;
				}
				break;

			case ByteElementSize::Words:
				if( static_cast<size_t>( index ) < ( oteReceiver->BytesSize() / 2 ) ) {
					uint16_t value = reinterpret_cast<WordsOte*>( oteReceiver )->m_location->m_fields[ index ];
					*newSp = IntegerObjectOf( value );
					return newSp;
				}
				break;

			case ByteElementSize::Quads:
				if( static_cast<size_t>( index ) < ( oteReceiver->BytesSize() / 4 ) ) {
					uint32_t value = reinterpret_cast<QuadsOte*>( oteReceiver )->m_location->m_fields[ index ];
					*newSp = IntegerObjectOf( value );
					return newSp;
				}
				break;

			default:
				__assume( false );
				return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
			}

			// Out of bounds
			return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
		}
	}
	// Index not a smallinteger
	return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
}

Oop* ObjectPrimitives::InstVarAtPut( Oop* const sp, primargcount_t )
{
	Oop* const newSp = sp - 2;
	Ote* oteReceiver = FromOop<Ote*>( *newSp );
	Oop oopIndex = *( sp - 1 );

	if( IsIntegerObject( oopIndex ) ) {
		SmallInteger index = IntegerValueOf( oopIndex ) - 1;
		if( index >= 0 ) {
			if( oteReceiver->m_flags.pointer ) {
				// Store into pointer object

				ptrdiff_t size = oteReceiver->PointersSizeForUpdate();
				VariantObject* pointerObj = reinterpret_cast<PointersOte*>( oteReceiver )->m_location;

				if( index < size ) {
					Oop newValue = *sp;
					ObjectMemory::CountUp( newValue );
					Oop oldValue = pointerObj->m_fields[ index ];
					pointerObj->m_fields[ index ] = newValue;
					ObjectMemory::CountDown( oldValue );
					*newSp = newValue;
					return newSp;
				} else {
					// Out of bounds or immutable
					return Primitive::Failure( size < 0 ? _PrimitiveFailureCode::AccessViolation : _PrimitiveFailureCode::OutOfBounds );
				}
			} else {
				// Store into byte object

				Oop oopValue = *sp;
				if( IsIntegerObject( oopValue ) ) {
					const SmallUinteger newValue = IntegerValueOf( oopValue );
					const ptrdiff_t size = oteReceiver->BytesSizeForUpdate();

					switch( ObjectMemory::GetBytesElementSize( reinterpret_cast<BytesOte*>( oteReceiver ) ) ) {
					case ByteElementSize::Bytes:
						if( newValue <= UINT8_MAX ) {
							if( index < size ) {
								reinterpret_cast<BytesOte*>( oteReceiver )->m_location->m_fields[ index ] = static_cast<uint8_t>( newValue );
								*newSp = oopValue;
								return newSp;
							} else {
								// Out of bounds or immutable
								return Primitive::Failure( size < 0 ? _PrimitiveFailureCode::AccessViolation : _PrimitiveFailureCode::OutOfBounds );
							}
						}
						return Primitive::Failure( _PrimitiveFailureCode::IntegerOutOfRange );

					case ByteElementSize::Words:
						if( newValue <= UINT16_MAX ) {
							if( index < ( size / 2 ) ) {
								reinterpret_cast<WordsOte*>( oteReceiver )->m_location->m_fields[ index ] = static_cast<uint16_t>( newValue );
								*newSp = oopValue;
								return newSp;
							} else {
								// Out of bounds or immutable
								return Primitive::Failure( size < 0 ? _PrimitiveFailureCode::AccessViolation : _PrimitiveFailureCode::OutOfBounds );
							}
						}
						return Primitive::Failure( _PrimitiveFailureCode::IntegerOutOfRange );

					case ByteElementSize::Quads:
						if( !FitsIn32Bits( IntegerValueOf( oopValue ) ) )
							return Primitive::Failure( _PrimitiveFailureCode::IntegerOutOfRange );
						if( index < ( size / 4 ) ) {
							reinterpret_cast<QuadsOte*>( oteReceiver )->m_location->m_fields[ index ] = static_cast<uint32_t>( newValue );
							*newSp = oopValue;
							return newSp;
						} else {
							// Out of bounds or immutable
							return Primitive::Failure( size < 0 ? _PrimitiveFailureCode::AccessViolation : _PrimitiveFailureCode::OutOfBounds );
						}

					default:
						__assume( false );
						return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
					}
				}
				// Not a SmallInteger
				return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
			}
		}
		// Negative index
		return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
	}

	// Index not a smallinteger
	return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
}

Oop* ObjectPrimitives::ReplacePointers( Oop* const sp, primargcount_t )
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

	PointersOte* argPointer = FromOop<PointersOte*>( *( sp - 3 ) );
	if( IsIntegerObject( argPointer ) || !argPointer->IsPointers() )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Argument MUST be pointer object

	if( stop >= start ) {
		if( startAt < 1 || start < 1 )
			return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Out-of-bounds

		// Empty move if stop before start, is considered valid regardless (strange but true)
		// this is the convention adopted by most implementations.

		// We can test that we're not going to write off the end of the argument
		auto length = argPointer->PointersSizeForUpdate();

		auto toOffset = argPointer->m_oteClass->m_location->FixedFields();

		// Adjust to zero-based indices into variable fields of target
		stop = stop - 1 + toOffset;
		start = start - 1 + toOffset;

		if( stop >= length )
			return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // Bounds error (or object is immutable so size < 0)

		VariantObject* arg = reinterpret_cast<PointersOte*>( argPointer )->m_location;
		Oop* pTo = arg->m_fields;

		PointersOte* receiverPointer = FromOop<PointersOte*>( *( sp - 4 ) );

		size_t fromSize = receiverPointer->PointersSize();
		auto fromOffset = receiverPointer->m_oteClass->m_location->FixedFields();
		// Adjust to zero based index into variable fields of source
		startAt = startAt - 1 + fromOffset;

		auto stopAt = startAt + stop - start;
		if( stopAt >= static_cast<ptrdiff_t>( fromSize ) )
			return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );

		// Only works for pointer objects
		ASSERT( receiverPointer->IsPointers() );
		VariantObject* receiverObject = receiverPointer->m_location;

		Oop* pFrom = receiverObject->m_fields;

		// Overlapping upwards move?
		if( argPointer == receiverPointer && startAt < start ) {
			// Need to do backwards
			for( auto i = stop - start; i >= 0; i-- )
				ObjectMemory::StorePointerWithValue( pTo[ start + i ], pFrom[ startAt + i ] );
		} else {
			// Do forwards
			for( auto i = 0; i <= stop - start; i++ )
				ObjectMemory::StorePointerWithValue( pTo[ start + i ], pFrom[ startAt + i ] );
		}
	}

	// Answers the argument by moving it down over the receiver
	*( sp - 4 ) = ToOop( argPointer );
	return sp - 4;
}

Oop* ObjectPrimitives::BasicIdentityHash( Oop* const sp, primargcount_t )
{
	Ote* ote = FromOop<Ote*>( *sp );
	*sp = IntegerObjectOf( ote->IdentityHash() );
	return sp;
}

Oop* ObjectPrimitives::IdentityHash( Oop* const sp, primargcount_t )
{
	Ote* ote = FromOop<Ote*>( *sp );
	// Rotate the hash, so that objects whose hashes are near each other don't end
	// up together in a big collection: the low bits choose the place there, but
	// also the place in a method dictionary, which uses #basicIdentityHash. The
	// image holds collections filled with these hashes, so a change to the
	// rotation needs them rehashed.
	constexpr int Shift = 14;
	constexpr hash_t Mask = ( 1 << HashBits ) - 1;
	const hash_t hash = ote->IdentityHash();
	*sp = IntegerObjectOf( ( ( hash << Shift ) & Mask ) | ( hash >> ( HashBits - Shift ) ) );
	return sp;
}

Oop* ObjectPrimitives::GetImmutable( Oop* const sp, primargcount_t )
{
	Oop receiver = *sp;
	*sp = ToOop( IsIntegerObject( receiver ) || FromOop<Ote*>( receiver )->IsImmutable() ? Pointers.True : Pointers.False );
	return sp;
}

Oop* ObjectPrimitives::SetImmutable( Oop* const sp, primargcount_t )
{
	if( *sp == ToOop( Pointers.True ) ) {
		Oop receiver = *( sp - 1 );

		if( !IsIntegerObject( receiver ) )
			FromOop<Ote*>( receiver )->BeImmutable();
		return sp - 1;
	} else {
		Oop receiver = *( sp - 1 );

		// Marking object as mutable - cannot do this for SmallIntegers as these are always immutable
		if( !IsIntegerObject( receiver ) ) {
			FromOop<Ote*>( receiver )->BeMutable();
			return sp - 1;
		} else
			return Primitive::Failure( _PrimitiveFailureCode::ObjectTypeMismatch );
	}
}

Oop* ObjectPrimitives::ExtraInstanceSpec( Oop* const sp, primargcount_t )
{
	BehaviorOte* oteClass = FromOop<BehaviorOte*>( *sp );
	*sp = ( oteClass->m_location->m_instanceSpec.value >> 15 ) | 1;
	return sp;
}

// Set the special behavior bits of an object according to the mask
// Takes a SmallInteger argument, of which only the low order word is significant.
// The high order byte of the low order word specifies the AND mask, used to mask out bits,
// The low order byte of the low order word specifies the OR mask, used to mask in bits.
// The current value of the special behavior bits is then answered.
// The primitive ensures that the current values of bits which may affect the stability of the
// system cannot be modified.
// To query the current value of the special bits, pass in 16rFF00.
Oop* ObjectPrimitives::SetSpecialBehavior( Oop* const sp, primargcount_t )
{
	Oop oopMask = *sp;
	if( IsIntegerObject( oopMask ) ) {
		SmallInteger mask = IntegerValueOf( oopMask );
		Oop oopReceiver = *( sp - 1 );
		if( !IsIntegerObject( oopReceiver ) ) {
			static const uint8_t criticalPointerObjectFlags = static_cast<uint8_t>( OteFlags::PointerMask | OteFlags::MarkMask | OteFlags::FreeMask | OteFlags::SpaceMask );
			static const uint8_t criticalByteObjectFlags = static_cast<uint8_t>( OteFlags::PointerMask | OteFlags::MarkMask | OteFlags::FreeMask | OteFlags::SpaceMask | OteFlags::WeakOrZMask );

			Ote* oteReceiver = FromOop<Ote*>( oopReceiver );

			// Ensure the masks cannot affect the critical bits of the flags
			// the AND mask, must have the pointer, mark, and free bits set, to keep these bits
			// the OR mask, must have those bits reset so as not to add them
			uint8_t criticalFlags = oteReceiver->m_flags.pointer ? criticalPointerObjectFlags : criticalByteObjectFlags;
			uint8_t andMask = static_cast<uint8_t>( mask >> 8 ) | criticalFlags;
			uint8_t orMask = mask & static_cast<uint8_t>( ~criticalFlags );

			uint8_t oldFlags = oteReceiver->m_ubFlags;
			oteReceiver->m_ubFlags = ( oldFlags & andMask ) | orMask;

			ASSERT( oteReceiver->IsNullTerminated() == oteReceiver->m_oteClass->m_location->m_instanceSpec.nullTerminated );

			*( sp - 1 ) = IntegerObjectOf( oldFlags );
			return sp - 1;
		} else {
			// SmallIntegers can't have special behavior
			return Primitive::Failure( _PrimitiveFailureCode::ObjectTypeMismatch );
		}
	} else {
		// Mask is not a SmallInteger
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

static bool HasCompatibleShape( Ote* oteReceiver, Behavior* argClass )
{
	BehaviorOte* oteReceiverClass = oteReceiver->m_oteClass;
	Behavior* receiverClass = oteReceiverClass->m_location;

	InstanceSpecification sourceClassShape = receiverClass->m_instanceSpec;
	InstanceSpecification targetClassShape = argClass->m_instanceSpec;
	SmallUinteger diff = ( sourceClassShape.value ^ targetClassShape.value ) & ~InstanceSpecification::IndirectMask;

	if( diff == 0 )
		return true; // Exact match (ignoring indirection bit)

	diff &= ~( InstanceSpecification::FixedFieldsMask | InstanceSpecification::IndexableMask );
	if( diff == 0 ) {
		// Only the number of fixed fields or indexability is being changed. This is OK if:
		//	- target class is fixed size and that size is the same as the current size
		//	- target class is indexable, and the current size is sufficient to at least cover all its fixed fields
		// Whether the source is indexable or fixed not does not actually matter
		size_t pointerSize = oteReceiver->PointersSize();
		return targetClassShape.indexable
				   ? pointerSize >= targetClassShape.fixedFields
				   : pointerSize == targetClassShape.fixedFields;
	}

	return false;
}

Oop* ObjectPrimitives::ChangeBehavior( Oop* const sp, primargcount_t )
{
	// Receiver becomes an instance of the class specified as the argument - neither
	// receiver or arg may be SmallIntegers, and the shape of the receivers current class
	// must be identical to its new class.

	Oop arg = *sp;
	if( !IsIntegerObject( arg ) ) {
		BehaviorOte* oteClassArg = FromOop<BehaviorOte*>( arg );

		// We must determine if the argument is a Class - get the head strap out and
		// then remember :
		//	A class' class is an instance of Metaclass (e.g. if we send #class to
		//	to Object, then we get the Metaclass instance 'Object class') THEREFORE
		// The class of the class of a Class is Metaclass!

		if( oteClassArg->m_oteClass->m_oteClass == Pointers.ClassMetaclass ) {
			// We have established that the argument is indeed a Class object, now lets examine the receiver

			Oop receiver = *( sp - 1 );
			if( !IsIntegerObject( receiver ) ) {
				// The receiver is a non - immediate object
				Ote* oteReceiver = FromOop<Ote*>( receiver );
				if( oteReceiver->m_oteClass != oteClassArg ) {
					// We must check class shapes the same, so compare instance spec. of receivers class with that of new class by xor'ing together
					// and then checking if any of the important shape bits are different
					if( HasCompatibleShape( oteReceiver, oteClassArg->m_location ) ) {
						ObjectMemory::StorePointerWithValue( oteReceiver->m_oteClass, oteClassArg );
						return sp - 1;
					}
				} else {
					// No change
					return sp - 1;
				}

				// Shapes differ in significant ways
				return Primitive::Failure( _PrimitiveFailureCode::ObjectTypeMismatch );
			} else {
				if( oteClassArg != Pointers.ClassSmallInteger ) {
					// The receiver is a SmallInteger, and can be mutated to a variable byte object
					// which we have to allocate
					if( !oteClassArg->m_location->m_instanceSpec.pointers ) {
						BytesOte* oteBytes = ObjectMemory::NewByteObject<false, false>( oteClassArg, sizeof( SmallUinteger ) );
						oteClassArg->CountUp();
						*reinterpret_cast<SmallUinteger*>( oteBytes->m_location->m_fields ) = IntegerValueOf( receiver );

						// We've created a new object, so must replace the receiver at stack top
						*( sp - 1 ) = ToOop( oteBytes );
						ZeroCountTable::Add( reinterpret_cast<Ote*>( oteBytes ) );
						return sp - 1;
					}
				} else {
					// No change
					return sp - 1;
				}

				// Can't change class of SmallInteger to a pointer object class
				return Primitive::Failure( _PrimitiveFailureCode::ObjectTypeMismatch );
			}
		}
		// Arg is not a class
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
	// Arg is a SmallInteger (not a class)
	return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
}

Oop* ObjectPrimitives::Become( Oop* const sp, primargcount_t )
{
	Oop arg = *sp;
	if( !IsIntegerObject( arg ) ) {
		Ote* oteArg = FromOop<Ote*>( arg );
		if( !ObjectTable::IsPermanent( oteArg ) ) {
			Oop receiver = *( sp - 1 );
			if( !IsIntegerObject( receiver ) ) {
				Ote* oteReceiver = FromOop<Ote*>( receiver );
				if( !ObjectTable::IsPermanent( oteReceiver ) ) {
					// THIS MUST BE CHANGED IF OTE LAYOUT CHANGED.
					// Note that we swap the location pointer(obviously), the class pointer(as we
					// aren't swapping the class), and flags. All belong with the object.
					// We don't swap the identity hash or count, as these belong with the pointer (identity)

					// Exchange body pointers
					std::swap( oteReceiver->m_location, oteArg->m_location );
					// Exchange class pointers
					std::swap( oteReceiver->m_oteClass, oteArg->m_oteClass );
					// Exchange object sizes(I think it is right to swap immutability bit over too ? )
					std::swap( oteReceiver->m_size, oteArg->m_size );
					// Exchange first 8 bits of flags(exclude identityHash and ref.count)
					std::swap( oteReceiver->m_ubFlags, oteArg->m_ubFlags );

					return sp - 1;
				}
			}
			// Invalid receiver
			return Primitive::Failure( _PrimitiveFailureCode::ObjectTypeMismatch );
		}
	}

	// Invalid arg
	return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
}

Oop* ObjectPrimitives::Resize( Oop* const sp, primargcount_t )
{
	Oop integerPointer = *sp;

	if( !IsIntegerObject( integerPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Size not a positive SmallInteger

	SmallInteger newSize = IntegerValueOf( integerPointer );
	if( newSize < 0 )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );

	Oop oopReceiver = *( sp - 1 );
	if( IsIntegerObject( oopReceiver ) )
		return Primitive::Failure( _PrimitiveFailureCode::ObjectTypeMismatch );
	Ote* oteReceiver = FromOop<Ote*>( oopReceiver );

	if( oteReceiver->IsPointers() ) {
		Behavior* behavior = oteReceiver->m_oteClass->m_location;
		if( !behavior->IsIndexable() )
			return Primitive::Failure( _PrimitiveFailureCode::ObjectTypeMismatch );

		size_t newPointerSize = static_cast<size_t>( newSize ) + behavior->FixedFields();

		ptrdiff_t currentPointerSize = oteReceiver->PointersSizeForUpdate();
		if( currentPointerSize == (ptrdiff_t) newPointerSize ) {
			// No change, succeed
			return sp - 1;
		}

		if( currentPointerSize < 0 ) {
			// Immutable
			return Primitive::Failure( _PrimitiveFailureCode::AccessViolation );
		}

		// Changing size of mutable pointer object
		bool bCountDownRemoved = reinterpret_cast<Ote*>( Interpreter::m_registers.m_oteActiveProcess ) != oteReceiver;
		VariantObject* pNew = ObjectMemory::Resize(
			reinterpret_cast<PointersOte*>( oteReceiver ),
			newPointerSize,
			bCountDownRemoved );
		if( pNew == nullptr )
			return Primitive::Failure( _PrimitiveFailureCode::NoMemory );
	} else {
		ptrdiff_t currentByteSize = oteReceiver->BytesSizeForUpdate();
		if( currentByteSize == static_cast<ptrdiff_t>( newSize ) ) {
			// No change, succeed
			return sp - 1;
		}

		if( currentByteSize < 0 ) {
			// Immutable
			return Primitive::Failure( _PrimitiveFailureCode::AccessViolation );
		}

		// Changing size of mutable byte object
		VariantByteObject* pNew = ObjectMemory::Resize( reinterpret_cast<BytesOte*>( oteReceiver ), newSize );
		if( pNew == nullptr && newSize != 0 )
			return Primitive::Failure( _PrimitiveFailureCode::NoMemory );
	}

	return sp - 1;
}
