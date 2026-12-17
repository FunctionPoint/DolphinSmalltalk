#pragma once

// AllocationPrimitives.h: the primitives that create objects: new instances
// of a class and copies (AllocationPrimitives.cpp). The two that take the new
// object's fields from the stack, NewFromStack and NewInitialized, set the
// interpreter's stack pointer before they add the object to the ZCT, so that
// reconciling the ZCT can free the arguments.

#include "Primitive.h"

class AllocationPrimitives
{
public:
	// Behavior>>#new, #basicNew (an instance of a class with no indexed
	// fields, its fields nil)
	static Oop* New( Oop* const sp, primargcount_t argCount );

	// Behavior>>#new:, #basicNew:, and with a second argument the initial
	// value of the indexed fields (nil, or zero bytes, without it)
	static Oop* NewWithArg( Oop* const sp, primargcount_t argCount );

	// Behavior>>#newFixed:, #basicNewFixed: (a byte object; fails for a
	// pointer class)
	static Oop* NewPinned( Oop* const sp, primargcount_t argCount );

	// Behavior>>#new:max: (an object in virtual memory that can grow, such as
	// a Process)
	static Oop* NewVirtual( Oop* const sp, primargcount_t argCount );

	// Object>>#shallowCopy, #basicShallowCopy
	static Oop* ShallowCopy( Oop* const sp, primargcount_t argCount );

	// ArrayedCollection>>#copyFrom:to:
	static Oop* CopyFromTo( Oop* const sp, primargcount_t argCount );

	// Array class>>#newFromStack: (the argument is the number of elements,
	// which are on the stack below the receiver)
	static Oop* NewFromStack( Oop* const sp, primargcount_t argCount );

	// Point class>>#x:y:, Array class>>#with:, ... (an instance whose first
	// fields are the arguments, and the rest nil)
	static Oop* NewInitialized( Oop* sp, primargcount_t argCount );
};
