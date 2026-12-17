#pragma once

/******************************************************************************

	File: StExternal.h

	Description:

	VM representation of Smalltalk external interfacing classes.

	N.B. Some of the classes here defined are well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StObject.h"
#include <cstdint>

struct ComThunk {
	PROC* vtable;
	DWORD* argSizes;
	DWORD id;
	DWORD subId;
};

namespace St {
class ExternalStructure : public Object
{
public:
	OteRef<BytesOte> m_contents;

	static StructureOte* NewRefStruct( BehaviorOte* classPointer, void* ptr );
	static Ote* NewPointer( BehaviorOte* classPointer, void* ptr );
	static Ote* New( BehaviorOte* classPointer, void* pContents );
};

// Really a subclass of ByteArray
class DwordBytes : public Object
{
public:
	uint32_t m_dwValue;
};

// ExternalHandle and ExternalAddress are byte objects that hold a handle or an
// address in 8 bytes. They are read and written through their object table
// entries, which know the size, so an object with fewer bytes reads as its
// bytes zero-extended, and is written with as many as it holds.
class ExternalHandle : public Object
{
public:
	uint8_t m_bytes[];

	template <class T>
	static HANDLE Value( const TypedOte<T>* ote )
	{
		return ValueOf( ote->m_location, ote->Size() );
	}

	template <class T>
	static void SetValue( TypedOte<T>* ote, HANDLE value )
	{
		SetValueOf( ote->m_location, ote->Size(), value );
	}

	static HANDLE ValueOf( const void* bytes, size_t size );
	static void SetValueOf( void* bytes, size_t size, HANDLE value );

	static HandleOte* New( HANDLE hValue );
	static HANDLE HandleFromOop( Oop oopHandle );
	static Oop IntegerOrNew( HANDLE hValue );
};

class ExternalAddress : public Object
{
public:
	uint8_t m_bytes[];

	// The address held by an ExternalAddress, or by an instance of another
	// indirect class (an ExternalAddress subclass)
	template <class T>
	static void* Value( const TypedOte<T>* ote )
	{
		return ValueOf( ote->m_location, ote->Size() );
	}

	template <class T>
	static void SetValue( TypedOte<T>* ote, const void* value )
	{
		SetValueOf( ote->m_location, ote->Size(), value );
	}

	static void* ValueOf( const void* bytes, size_t size );
	static void SetValueOf( void* bytes, size_t size, const void* value );

	static AddressOte* New( void* ptrValue );
	// A new instance of an indirect class holding the address
	static AddressOte* New( BehaviorOte* classPointer, const void* value );
};

class DescriptorBytes;
typedef TypedOte<DescriptorBytes> DescriptorOte;

// Not a real class, but useful all the same
class DescriptorBytes : public Object
{
public:
	uint8_t m_callingConvention;
	uint8_t m_argumentCount;
	uint8_t m_returnType;
	uint8_t m_returnClass;
	uint8_t m_args[];

	static size_t ArgsLen( DescriptorOte* ote );
};

class ExternalDescriptor : public Object
{
public:
	OteRef<DescriptorOte> m_descriptor; // Byte array of descriptor bytes
	OteRef<Ote> m_literals[];
};

class ExternalLibrary : public Object
{
public:
	OteRef<HandleOte> m_handle;
};
} // namespace St
