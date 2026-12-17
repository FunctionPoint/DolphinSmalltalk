#pragma once

// StackResult.h: storing a result into a stack slot: an integer as a
// SmallInteger if it fits, else a new LargeInteger, which goes into the zero
// count table, or a code point as a Character. Used by the bytecode loop and
// the primitives; the external buffer primitives take one of these functions
// as a template argument.

#include "ObjectMemory.h"

class StackResult
{
public:
	// A value known to fit in a SmallInteger
	static void SmallValue( Oop* const sp, SmallInteger value );

	static void Signed32( Oop* const sp, int32_t value );
	static void Unsigned32( Oop* const sp, uint32_t value );
	static void IntPtr( Oop* const sp, intptr_t value );
	static void UIntPtr( Oop* const sp, uintptr_t value );
	static void Signed64( Oop* const sp, int64_t value );
	static void Unsigned64( Oop* const sp, uint64_t value );

	// The Character for codePoint: one of the fixed ANSI Characters if there is
	// one, else a new Character (which goes into the zero count table)
	static void CodePoint( Oop* const sp, char32_t codePoint );
};
