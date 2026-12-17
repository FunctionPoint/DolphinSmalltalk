#pragma once

// ObjectPrimitives.h: the primitives that work on any object, reading or
// changing its class, its size, its fields, its identity or its flags
// (ObjectPrimitives.cpp). Only Resize uses interpreter state: it treats the
// active process differently, as its stack isn't reference counted.

#include "Primitive.h"

class ObjectPrimitives
{
public:
	// #class, #basicClass
	static Oop* Class( Oop* const sp, primargcount_t argCount );

	// #==
	static Oop* Identical( Oop* const sp, primargcount_t argCount );

	// #isKindOf:
	static Oop* IsKindOf( Oop* const sp, primargcount_t argCount );

	// #size, #basicSize: the number of indexed fields. Never called for a
	// SmallInteger, and can't fail.
	static Oop* Size( Oop* const sp, primargcount_t argCount );

	// #resize:, #basicResize: (change the number of indexed fields)
	static Oop* Resize( Oop* const sp, primargcount_t argCount );

	// #basicAt:, #basicAt:put: (the indexed fields, after the fixed ones)
	static Oop* BasicAt( Oop* const sp, const primargcount_t argCount );
	static Oop* BasicAtPut( Oop* const sp, primargcount_t argCount );

	// #instVarAt:, #instVarAt:put: (all the fields, fixed ones first)
	static Oop* InstVarAt( Oop* const sp, primargcount_t argCount );
	static Oop* InstVarAtPut( Oop* const sp, primargcount_t argCount );

	// Array>>#replaceElementsOf:from:to:startingAt:
	static Oop* ReplacePointers( Oop* const sp, primargcount_t argCount );

	// #basicIdentityHash, #identityHash
	static Oop* BasicIdentityHash( Oop* const sp, primargcount_t argCount );
	static Oop* IdentityHash( Oop* const sp, primargcount_t argCount );

	// #isImmutable, #isImmutable:
	static Oop* GetImmutable( Oop* const sp, primargcount_t argCount );
	static Oop* SetImmutable( Oop* const sp, primargcount_t argCount );

	// Behavior>>#extraInstanceSpec
	static Oop* ExtraInstanceSpec( Oop* const sp, primargcount_t argCount );

	// #setSpecialBehavior: (the object's flags, other than the critical ones)
	static Oop* SetSpecialBehavior( Oop* const sp, primargcount_t argCount );

	// #becomeA:, #becomeAn: (change the class of the receiver to one of the
	// same shape)
	static Oop* ChangeBehavior( Oop* const sp, primargcount_t argCount );

	// #become: (swap the receiver and the argument)
	static Oop* Become( Oop* const sp, primargcount_t argCount );
};
