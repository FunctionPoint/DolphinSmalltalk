#pragma once

// Primitive.h: the calling convention of the VM's primitives, the functions in
// the primitive table (PrimitivesTable.cpp). A primitive is given the stack
// pointer, with the receiver and its arguments on top, and the number of
// arguments. If it succeeds it answers the new stack pointer, which points to
// its result; if it fails it answers Primitive::Failure( code ), and the
// method's Smalltalk code runs instead.

#include "ObjectMemory.h"
#include "PrimitiveFailureCode.h"

typedef uintptr_t argcount_t;
typedef argcount_t primargcount_t;

class Primitive
{
public:
	typedef Oop*( *Function )( Oop* const sp, primargcount_t argCount );

	// What a primitive that fails with failureCode answers: the code's
	// SmallInteger Oop, zero-extended, in place of a stack pointer
	static Oop* Failure( _PrimitiveFailureCode failureCode );

	// The failure code (a SmallInteger Oop) in what a failed primitive answered
	static Oop FailureCode( Oop* result );

	// The primitive of the unused entries in the table, which always fails
	static Oop* Unused( Oop* const sp, primargcount_t argCount );
};
