#pragma once

// A BlockClosure's argument and temporary counts, packed into one word that
// looks like a SmallInteger (its lowest bit is set), so that the garbage
// collector and the image see it as an integer rather than an object pointer.
// The compiler fills it in for a block it creates as a literal, and the
// interpreter for a block it creates at run time; the interpreter reads it to
// set up the block's frame when the block is activated.

#include "StMethodHeader.h"

// The size of an Oop, of which only the low 4 bytes are used: whoever fills it in
// clears the others.
struct alignas( Oop ) BlockInfo {
	uint8_t isInteger;				  // Must be 1, so that the word is a SmallInteger
	methodargcount_t argumentCount;	  // Number of arguments expected
	stacktempcount_t stackTempsCount; // Number of extra temp slots to allocate in the stack when activated
	envtempcount_t envTempsCount;	  // Number of shared temps slots to allocate in heap context when activated
};
