#pragma once

// ProcAddressCache: the addresses of the DLL functions that external call
// methods have looked up. A method's descriptor has only 4 bytes for the
// address, too few for a 64-bit one, so the descriptor holds a number in this
// table instead. The table belongs to the process: when the image starts, the
// image clears the numbers its methods kept from the previous session.
//
// An entry remembers the descriptor that it was made for, so a number that
// doesn't belong to the descriptor (left from another session, or copied with
// the method's literals) is never used: the function is looked up again.
// Overlapped calls look functions up on threads of their own, so the table is
// locked.

namespace ExtCall {
struct ExternalMethodDescriptor;
}

class ProcAddressCache
{
public:
	// The function cached for the descriptor, or nullptr if it hasn't been
	// looked up yet
	static FARPROC Lookup( const ExtCall::ExternalMethodDescriptor* descriptor );

	// Cache the function for the descriptor, and store its number in the
	// descriptor
	static void Add( ExtCall::ExternalMethodDescriptor* descriptor, FARPROC proc );
};
