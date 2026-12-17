/******************************************************************************

	File: StExternal.cpp

	Description:

	The implementation of the external object classes (StExternal.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "OtePools.h"
#include "StBehavior.h"
#include "StExternal.h"
#include "StByteArray.h"

using namespace St;

///////////////////////////////////////////////////////////////////////////////
// Handles and addresses in byte objects

void* ExternalAddress::ValueOf( const void* bytes, size_t size )
{
	void* value = nullptr;
	memcpy( &value, bytes, ( std::min )( size, sizeof( value ) ) );
	return value;
}

void ExternalAddress::SetValueOf( void* bytes, size_t size, const void* value )
{
	memcpy( bytes, &value, ( std::min )( size, sizeof( value ) ) );
}

AddressOte* ExternalAddress::New( void* ptr )
{
	return New( Pointers.ClassExternalAddress, ptr );
}

AddressOte* ExternalAddress::New( BehaviorOte* classPointer, const void* value )
{
	return reinterpret_cast<AddressOte*>( OtePools::NewUint64( reinterpret_cast<uintptr_t>( value ), classPointer ) );
}

HANDLE ExternalHandle::ValueOf( const void* bytes, size_t size )
{
	HANDLE value = nullptr;
	memcpy( &value, bytes, ( std::min )( size, sizeof( value ) ) );
	return value;
}

void ExternalHandle::SetValueOf( void* bytes, size_t size, HANDLE value )
{
	memcpy( bytes, &value, ( std::min )( size, sizeof( value ) ) );
}

HandleOte* ExternalHandle::New( HANDLE hValue )
{
	return reinterpret_cast<HandleOte*>( OtePools::NewUint64( reinterpret_cast<uintptr_t>( hValue ), Pointers.ClassExternalHandle ) );
}

// Answer either a SmallInteger or an ExternalHandle (if too big) to hold
// the specified handle.
Oop ExternalHandle::IntegerOrNew( HANDLE hValue )
{
	const uintptr_t value = reinterpret_cast<uintptr_t>( hValue );
	return IsPositiveIntegerValue( value ) ? IntegerObjectOf( static_cast<SmallInteger>( value ) ) : ToOop( New( hValue ) );
}

// Answer the handle held by a SmallInteger or an ExternalHandle.
HANDLE ExternalHandle::HandleFromOop( Oop oopHandle )
{
	if( IsIntegerObject( oopHandle ) )
		return reinterpret_cast<HANDLE>( static_cast<intptr_t>( IntegerValueOf( oopHandle ) ) );
	else
		return Value( FromOop<HandleOte*>( oopHandle ) );
}

size_t DescriptorBytes::ArgsLen( DescriptorOte* ote )
{
	return ote->Size() - offsetof( DescriptorBytes, m_args );
}

///////////////////////////////////////////////////////////////////////////////
// Helpers for creating new structures and structure pointers.
// N.B. Requires intimate knowledge of the layout of the ExternalStructure
// subclasses!!

StructureOte* ExternalStructure::NewRefStruct( BehaviorOte* classPointer, void* ptr )
{
	StructureOte* resultPointer = reinterpret_cast<StructureOte*>( ObjectMemory::NewPointerObject( classPointer ) );
	ExternalStructure& extStruct = *resultPointer->m_location;
	AddressOte* oteAddress = ExternalAddress::New( ptr );
	extStruct.m_contents = reinterpret_cast<BytesOte*>( oteAddress );
	extStruct.m_contents->m_count = 1;
	return resultPointer;
}

///////////////////////////////////////////////////////////////////////////////
// Answer a new ExternalStructure pointer of the specified class with the specified pointer value

Ote* ExternalStructure::NewPointer( BehaviorOte* classPointer, void* ptr )
{
	Ote* resultPointer;
	Behavior& behavior = *classPointer->m_location;
	if( behavior.IsPointers() ) {
		resultPointer = reinterpret_cast<Ote*>( NewRefStruct( classPointer, ptr ) );
	} else {
		if( behavior.IsIndirect() ) {
			resultPointer = reinterpret_cast<Ote*>( ExternalAddress::New( classPointer, ptr ) );
		} else {
			size_t nSize = behavior.ExtraSpec();
			BytesOte* oteBytes = ObjectMemory::NewByteObject( classPointer, nSize, ptr );
			resultPointer = reinterpret_cast<Ote*>( oteBytes );
		}
		classPointer->CountUp();
	}

	return resultPointer;
}

///////////////////////////////////////////////////////////////////////////////
// Answer a new ExternalStructure pointer of the specified class with the specified pointer value

Ote* ExternalStructure::New( BehaviorOte* classPointer, void* ptr )
{
	Ote* resultPointer;
	Behavior& behavior = *classPointer->m_location;
	BytesOte* bytesPointer;
	auto size = behavior.ExtraSpec();
	if( behavior.IsPointers() ) {
		StructureOte* otePointers = reinterpret_cast<StructureOte*>( ObjectMemory::NewPointerObject( classPointer ) );
		ExternalStructure* extStruct = otePointers->m_location;
		bytesPointer = ObjectMemory::NewByteObject<false, false>( Pointers.ClassByteArray, size );
		extStruct->m_contents = bytesPointer;
		bytesPointer->m_count = 1;
		resultPointer = reinterpret_cast<Ote*>( otePointers );
	} else {
		bytesPointer = ObjectMemory::NewByteObject<false, false>( classPointer, size );
		// N.B. NewByteObject does not inc. ref count of class when not initializing
		classPointer->CountUp();
		resultPointer = reinterpret_cast<Ote*>( bytesPointer );
	}

	VariantByteObject* bytes = bytesPointer->m_location;
	memcpy( bytes->m_fields, ptr, size );
	return resultPointer;
}
