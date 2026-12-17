#pragma once

// OlePrimitives.h: the primitives that work on OLE data (OlePrimitives.cpp).
// They use no interpreter state.

#include "Primitive.h"

class OlePrimitives
{
public:
	// VARIANT>>#value: the value of a VARIANT as a Smalltalk object (a
	// reference to the value, as an ExternalStructure, for a VT_BYREF variant).
	// Fails for the types the image converts itself.
	static Oop* VariantValue( Oop* const sp, primargcount_t argCount );
};
