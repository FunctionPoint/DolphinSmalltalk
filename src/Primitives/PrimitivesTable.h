#pragma once

// PrimitivesTable.h: the primitive table (PrimitivesTable.cpp), which maps a
// method's primitive index (its header's primitiveIndex) to the function that
// implements the primitive. The interpreter looks a primitive up there when it
// executes a method and when it fills the method cache.

#include "Primitive.h"

extern "C" alignas( 16 ) const Primitive::Function primitivesTable[ 256 ];
