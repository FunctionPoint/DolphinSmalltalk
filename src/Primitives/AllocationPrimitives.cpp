/******************************************************************************

	File: AllocationPrimitives.cpp

	Description:

	The primitives that create objects (class AllocationPrimitives).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "Interpreter.h"
#include "AllocationPrimitives.h"

// Smalltalk classes
#include "StBehavior.h"
#include "StVirtualObject.h"

using namespace St;

Oop* AllocationPrimitives::New( Oop* const sp, primargcount_t )
{
	// This form of C code results in something very close to the hand-coded assembler original for primitiveNew

	BehaviorOte* oteClass = FromOop<BehaviorOte*>( *sp );
	InstanceSpecification instSpec = oteClass->m_location->m_instanceSpec;
	if( !( instSpec.indexable || instSpec.nonInstantiable ) ) {
		PointersOte* newObj = ObjectMemory::NewPointerObject( oteClass, instSpec.fixedFields );
		*sp = ToOop( newObj );
		ZeroCountTable::Add( (Ote*) newObj );
		return sp;
	} else {
		return Primitive::Failure( instSpec.nonInstantiable ? _PrimitiveFailureCode::NonInstantiable : _PrimitiveFailureCode::ObjectTypeMismatch );
	}
}

Oop* AllocationPrimitives::NewWithArg( Oop* const sp, primargcount_t argc )
{
	BehaviorOte* oteClass = FromOop<BehaviorOte*>( *( sp - argc ) );
	Oop oopArg = *( sp - argc + 1 );
	// Unfortunately the compiler can't be persuaded to perform this using just the sar and conditional jumps on no-carry and signed;
	// it generates both the bit test and the shift.
	SmallInteger size;
	if( IsIntegerObject( oopArg ) && ( size = IntegerValueOf( oopArg ) ) >= 0 ) {
		InstanceSpecification instSpec = oteClass->m_location->m_instanceSpec;
		SmallUinteger mask = size == 0 ? 0 : InstanceSpecification::IndexableMask;
		if( ( instSpec.value & ( InstanceSpecification::NonInstantiableMask | mask ) ) == mask ) {
			if( instSpec.pointers ) {
				// We allow an extra argument to specify the initial values
				if( argc == 1 ) {
					PointersOte* newObj = ObjectMemory::NewPointerObject( oteClass, size + instSpec.fixedFields );
					*( sp - 1 ) = ToOop( newObj );
					ZeroCountTable::Add( reinterpret_cast<Ote*>( newObj ) );
					return sp - 1;
				} else {
					Oop oopValue = *( sp );
					const size_t fixed = instSpec.fixedFields;
					const size_t total = size + fixed;
					PointersOte* newObj = ObjectMemory::NewUninitializedPointerObject( oteClass, total );
					Oop* fields = newObj->m_location->m_fields;
					for( size_t i = fixed; i < total; i++ )
						fields[ i ] = oopValue;
					if( !IsIntegerObject( oopValue ) ) {
						Ote* oteValue = FromOop<Ote*>( oopValue );
						size_t totalCount = oteValue->m_count + size;
						oteValue->m_count = static_cast<count_t>( min( totalCount, Ote::maxCount ) );
					}
					*( sp - argc ) = ToOop( newObj );
					ZeroCountTable::Add( reinterpret_cast<Ote*>( newObj ) );
					return sp - argc;
				}
			} else if( argc == 1 ) {
				BytesOte* newObj = ObjectMemory::NewByteObject<true, true>( oteClass, size );
				*( sp - 1 ) = ToOop( newObj );
				ZeroCountTable::Add( reinterpret_cast<Ote*>( newObj ) );
				return sp - 1;
			} else {
				Oop oopValue = *( sp );
				SmallInteger value;
				if( IsIntegerObject( oopValue ) && ( value = IntegerValueOf( oopValue ) ) >= 0 && value <= 255 ) {
					BytesOte* newObj = ObjectMemory::NewByteObject<true, false>( oteClass, size );
					memset( newObj->m_location, static_cast<int>( value ), size );
					*( sp - argc ) = ToOop( newObj );
					ZeroCountTable::Add( reinterpret_cast<Ote*>( newObj ) );
					return sp - argc;
				} else {
					return Primitive::Failure( _PrimitiveFailureCode::IntegerOutOfRange );
				}
			}
		} else {
			// Not indexable, or non-instantiable
			return Primitive::Failure( instSpec.nonInstantiable ? _PrimitiveFailureCode::NonInstantiable : _PrimitiveFailureCode::ObjectTypeMismatch );
		}
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Size must be positive SmallInteger
	}
}

Oop* AllocationPrimitives::NewPinned( Oop* const sp, primargcount_t )
{
	BehaviorOte* oteClass = FromOop<BehaviorOte*>( *( sp - 1 ) );
	Oop oopArg = ( *sp );
	if( IsIntegerObject( oopArg ) ) {
		SmallInteger size = IntegerValueOf( oopArg );
		if( size >= 0 ) {
			InstanceSpecification instSpec = oteClass->m_location->m_instanceSpec;
			if( !( instSpec.pointers || instSpec.nonInstantiable ) ) {
				BytesOte* newObj = ObjectMemory::NewByteObject<true, true>( oteClass, size );
				*( sp - 1 ) = ToOop( newObj );
				ZeroCountTable::Add( reinterpret_cast<Ote*>( newObj ) );
				return sp - 1;
			} else {
				// Not bytes, or non-instantiable
				return Primitive::Failure( instSpec.nonInstantiable ? _PrimitiveFailureCode::NonInstantiable : _PrimitiveFailureCode::ObjectTypeMismatch );
			}
		}
	}

	return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Size must be positive SmallInteger
}

// Answer a new virtual object (such as a Process) with an initial number of indexed fields
// specified by the first argument, and a maximum number specified by the second argument.
Oop* AllocationPrimitives::NewVirtual( Oop* const sp, primargcount_t )
{
	Oop maxArg = *sp;
	SmallInteger maxSize;
	if( IsIntegerObject( maxArg ) && ( maxSize = IntegerValueOf( maxArg ) ) >= 0 ) {
		Oop initArg = *( sp - 1 );
		SmallInteger initialSize;
		if( IsIntegerObject( initArg ) && ( initialSize = IntegerValueOf( initArg ) ) >= 0 ) {
			BehaviorOte* receiverClass = FromOop<BehaviorOte*>( *( sp - 2 ) );
			InstanceSpecification instSpec = receiverClass->m_location->m_instanceSpec;
			if( instSpec.indexable && !instSpec.nonInstantiable ) {
				auto fixedFields = instSpec.fixedFields;
				VirtualOte* newObject = ObjectMemory::NewVirtualObject( receiverClass, initialSize + fixedFields, maxSize );
				if( newObject ) {
					*( sp - 2 ) = ToOop( newObject );
					// No point saving down SP before potential Zct reconcile as the init & max args must be SmallIntegers
					ZeroCountTable::Add( (Ote*) newObject );
					return sp - 2;
				} else {
					return Primitive::Failure( _PrimitiveFailureCode::NoMemory ); // OOM
				}
			} else {
				return Primitive::Failure( instSpec.nonInstantiable ? _PrimitiveFailureCode::NonInstantiable : _PrimitiveFailureCode::ObjectTypeMismatch ); // Non-indexable or abstract class
			}
		} else {
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // initialSize is not a positive SmallInteger
		}
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 ); // maxsize is not a positive SmallInteger
	}
}

Oop* AllocationPrimitives::ShallowCopy( Oop* const sp, primargcount_t )
{
	Ote* receiver = FromOop<Ote*>( *sp );
	ASSERT( !IsIntegerObject( receiver ) );

	Ote* copy = receiver->m_flags.pointer
					? (Ote*) ObjectMemory::ShallowCopy( reinterpret_cast<PointersOte*>( receiver ) )
					: (Ote*) ObjectMemory::ShallowCopy( reinterpret_cast<BytesOte*>( receiver ) );
	*sp = ToOop( copy );
	ZeroCountTable::Add( copy );
	return sp;
}

Oop* AllocationPrimitives::CopyFromTo( Oop* const sp, primargcount_t )
{
	Oop oopToArg = *sp;
	Oop oopFromArg = *( sp - 1 );
	Ote* oteReceiver = FromOop<Ote*>( *( sp - 2 ) );
	if( IsIntegerObject( oopToArg ) ) {
		if( IsIntegerObject( oopFromArg ) ) {
			SmallInteger from = IntegerValueOf( oopFromArg );
			SmallInteger to = IntegerValueOf( oopToArg );

			if( from > 0 ) {
				SmallInteger count = to - from + 1;
				if( count >= 0 ) {
					Ote* oteAnswer = ObjectMemory::CopyElements( oteReceiver, from - 1, count );
					if( oteAnswer != nullptr ) {
						*( sp - 2 ) = ToOop( oteAnswer );
						ZeroCountTable::Add( oteAnswer );
						return sp - 2;
					}
				}
			}

			// Bounds error
			return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds );
		} else {
			// Non positive SmallInteger 'from'
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
		}
	} else {
		// Non positive SmallInteger 'to'
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
	}
}

Oop* AllocationPrimitives::NewFromStack( Oop* const stackPointer, primargcount_t )
{
	BehaviorOte* oteClass = FromOop<BehaviorOte*>( *( stackPointer - 1 ) );

	Oop oopArg = ( *stackPointer );
	SmallInteger count;
	if( IsIntegerObject( oopArg ) && ( count = IntegerValueOf( oopArg ) ) >= 0 ) {
		// Note that instantiateClassWithPointers counts up the class,
		PointersOte* oteObj = ObjectMemory::NewUninitializedPointerObject( oteClass, count );
		VariantObject* obj = oteObj->m_location;

		Oop* sp = stackPointer;
		sp = sp - count - 1;
		while( --count >= 0 ) {
			oopArg = *( sp + count );
			ObjectMemory::CountUp( oopArg );
			obj->m_fields[ count ] = oopArg;
		}

		// Save down SP in case ZCT is reconciled on adding result
		Interpreter::m_registers.m_stackPointer = sp;
		*sp = ToOop( oteObj );
		ZeroCountTable::Add( (Ote*) oteObj );
		return sp;
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	}
}

Oop* AllocationPrimitives::NewInitialized( Oop* sp, primargcount_t argCount )
{
	Oop oopReceiver = *( sp - argCount );
	BehaviorOte* oteClass = FromOop<BehaviorOte*>( oopReceiver );
	InstanceSpecification instSpec = oteClass->m_location->m_instanceSpec;

	if( ( instSpec.value & ( InstanceSpecification::PointersMask | InstanceSpecification::NonInstantiableMask ) ) == InstanceSpecification::PointersMask ) {
		size_t minSize = instSpec.fixedFields;
		size_t i;
		if( instSpec.indexable ) {
			i = max( minSize, argCount );
		} else {
			if( argCount > minSize ) {
				// Not indexable, and too many fields
				return Primitive::Failure( _PrimitiveFailureCode::WrongNumberOfArgs );
			}
			i = minSize;
		}

		// Note that instantiateClassWithPointers counts up the class,
		PointersOte* oteObj = ObjectMemory::NewUninitializedPointerObject( oteClass, i );
		VariantObject* obj = oteObj->m_location;

		// nil out any extra fields
		const Oop nil = ToOop( Pointers.Nil );
		while( i > argCount )
			obj->m_fields[ --i ] = nil;

		while( i != 0 ) {
			i--;
			Oop oopArg = *sp--;
			ObjectMemory::CountUp( oopArg );
			obj->m_fields[ i ] = oopArg;
		}

		// Save down SP in case ZCT is reconciled on adding result, allowing unref'd args to be reclaimed
		Interpreter::m_registers.m_stackPointer = sp;
		*sp = ToOop( oteObj );
		ZeroCountTable::Add( (Ote*) oteObj );
		return sp;
	} else {
		return Primitive::Failure( instSpec.nonInstantiable ? _PrimitiveFailureCode::NonInstantiable : _PrimitiveFailureCode::ObjectTypeMismatch );
	}
}
