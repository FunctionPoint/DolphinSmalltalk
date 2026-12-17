#pragma once

// CallbackPrimitives.h: the primitives that end a callback from external code
// into Smalltalk (CallbackPrimitives.cpp), which use CallIn.

#include "Primitive.h"

class CallbackPrimitives
{
public:
	// ProcessorScheduler>>#primReturn:callback:
	static Oop* Return( Oop* const sp, primargcount_t argCount );

	// ProcessorScheduler>>#primUnwindCallback
	static Oop* Unwind( Oop* const sp, primargcount_t argCount );
};
