#pragma once

// ExternalBufferPrimitives.h: the primitives that read and write the memory of
// byte objects and external structures (ExternalBufferPrimitives.cpp). Offsets
// are in bytes and zero-based, unlike #at: and #at:put:. The receiver is a byte
// object, whose bounds are checked, or, in the Indirect versions, an
// ExternalAddress, whose memory can't be checked.

#include "Primitive.h"

class ExternalBufferPrimitives
{
public:
	// #yourAddress: the address of the receiver's bytes
	static Oop* AddressOf( Oop* const sp, primargcount_t argCount );

	// #isNull of ExternalIntegerBytes (a null pointer), and of an
	// ExternalStructure (its contents are nil, a null ExternalAddress, or zero)
	static Oop* BytesIsNull( Oop* const sp, primargcount_t argCount );
	static Oop* StructureIsNull( Oop* const sp, primargcount_t argCount );

	// Integers of type T: Store answers the value read as a Smalltalk integer
	// (a StackResult function), and a value written must be a SmallInteger
	// from MinVal to MaxVal
	template <typename T, auto Store>
	static Oop* IntegerAtOffset( Oop* const sp, primargcount_t argCount );
	template <typename T, auto Store>
	static Oop* IndirectIntegerAtOffset( Oop* const sp, primargcount_t argCount );
	template <typename T, SmallInteger MinVal, SmallInteger MaxVal>
	static Oop* IntegerAtOffsetPut( Oop* const sp, primargcount_t argCount );
	template <typename T, SmallInteger MinVal, SmallInteger MaxVal>
	static Oop* IndirectIntegerAtOffsetPut( Oop* const sp, primargcount_t argCount );

	// 32-bit integers written from a SmallInteger, or from any 4-byte object, or
	// an 8-byte one whose top half is zero (such as a LargeInteger)
	static Oop* UInt32AtOffsetPut( Oop* const sp, primargcount_t argCount );
	static Oop* IndirectUInt32AtOffsetPut( Oop* const sp, primargcount_t argCount );
	static Oop* Int32AtOffsetPut( Oop* const sp, primargcount_t argCount );
	static Oop* IndirectInt32AtOffsetPut( Oop* const sp, primargcount_t argCount );

	// Pointer-sized integers written from a SmallInteger, a LargeInteger in
	// range (unsigned: also the positive values above the signed maximum), or
	// any other 4-byte (zero extended) or 8-byte object
	static Oop* UIntPtrAtOffsetPut( Oop* const sp, primargcount_t argCount );
	static Oop* IntPtrAtOffsetPut( Oop* const sp, primargcount_t argCount );
	static Oop* IndirectUIntPtrAtOffsetPut( Oop* const sp, primargcount_t argCount );
	static Oop* IndirectIntPtrAtOffsetPut( Oop* const sp, primargcount_t argCount );

	// Floating point numbers of type T (float or double), read as a Float, and
	// written from a Float or a SmallInteger. Unlike the integer accessors, each
	// takes either kind of receiver.
	template <typename T>
	static Oop* FloatAtOffset( Oop* const sp, primargcount_t argCount );
	template <typename T>
	static Oop* FloatAtOffsetPut( Oop* const sp, primargcount_t argCount );

	// An 80-bit x87 extended-precision number, read as a Float
	static Oop* LongDoubleAtOffset( Oop* const sp, primargcount_t argCount );
};
