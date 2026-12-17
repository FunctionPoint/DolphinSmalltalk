#pragma once

// CallbackArgs: where the arguments of a call into Smalltalk through the
// callback entry points (CallInEntries.asm) are. The entry stores the four
// argument registers in the caller's home space, so the arguments are
// contiguous 8-byte slots, starting at slots; but a floating point argument in
// one of the first four positions is passed in an XMM register instead, so the
// entry keeps copies of XMM0-3 here as well. While the callback runs, CallIn
// keeps a chain of them (outer), through which the primitives that read
// callback arguments find the XMM copies.
//
// The layout is fixed by CallInEntries.asm.

#include <cstdint>

struct CallbackArgs {
	uint64_t* slots;
	double xmm[ 4 ];
	CallbackArgs* outer;
};

static_assert( sizeof( CallbackArgs ) == 48 );
