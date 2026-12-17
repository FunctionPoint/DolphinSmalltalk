#pragma once

/******************************************************************************

	File: StObject.h

	Description:

	VM representation of base Object class.

	As of 3.10 VM, class moved to OTE

******************************************************************************/

constexpr size_t ObjectHeaderSize = 0u;
constexpr size_t ObjectByteSize = ObjectHeaderSize * sizeof( Oop );

// The size in bytes of an object with count pointers
constexpr size_t SizeOfPointers( size_t count )
{
	return ( count + ObjectHeaderSize ) * sizeof( Oop );
}

// Turn off warning about zero length arrays
#pragma warning( disable : 4200 )

namespace St {
class Object
{
public:
	static constexpr size_t FixedSize = 0;
};

// The Variant... classes are not real Smalltalk classes. Each views the body of
// an object of any class as an array of slots of one size: pointers
// (VariantObject, PointersOte), bytes (VariantByteObject, BytesOte), or 16-bit
// or 32-bit elements (VariantWordObject, VariantQuadObject). They are for code
// that works on any object, going only by its flags and its class's instance
// specification: the generic primitives such as basicAt:, instance variable
// access in the interpreter, allocation, garbage collection, become:, and image
// load and save. Code that knows an object's class uses that class's own St...
// type instead. "Variant" means "of whatever class", not the COM VARIANT.

class VariantByteObject : public Object
{
public:
	uint8_t m_fields[];
};

class VariantWordObject : public Object
{
public:
	uint16_t m_fields[];
};

class VariantQuadObject : public Object
{
public:
	uint32_t m_fields[];
};

class VariantCharObject : public Object
{
public:
	char m_characters[];
};

// Useful for accessing an object by index
class VariantObject : public Object
{
public:
	Oop m_fields[];
};

enum class StringEncoding : uint8_t {
	Ansi,
	Utf8,
	Utf16,
	Utf32
};
} // namespace St

typedef St::Object* POBJECT;

#include "Ote.h"
