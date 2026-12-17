#pragma once

// WindowPrimitives.h: the window primitives (WindowPrimitives.cpp), which use
// WindowBridge. They use no interpreter state.

#include "Primitive.h"

class WindowPrimitives
{
public:
	// View>>#primHookWindowCreate: (have the next window created on this
	// thread passed to the receiver to be subclassed, or cancel that)
	static Oop* HookWindowCreate( Oop* const sp, primargcount_t argCount );
};
