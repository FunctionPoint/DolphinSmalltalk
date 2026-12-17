#pragma once

// ExternalCalls.h: calling external functions (ExternalCalls.cpp): functions in
// DLLs, and virtual functions of C++ and COM objects. The arguments on the
// Smalltalk stack are converted as the method's descriptor (its first literal)
// says, the function is called through libffi (FfiCall.cpp), and the result is
// converted back to an object. Overlapped calls run the same call on a thread
// of their own (OverlappedCall, OverlappedCall.cpp).

#include "Primitive.h"
#include "OteTypes.h"

// ExtCall: the format of compiled external call methods, which the compiler
// writes and these primitives read (Api/ExternalCallFormat.h)
namespace ExtCall {
struct ExternalMethodDescriptor;
} // namespace ExtCall

class Registers;
class OverlappedCall;

class ExternalCalls
{
public:
	// The primitives: call a function in a DLL (the receiver is the
	// ExternalLibrary), or a virtual function of a C++ or COM object
	static Oop* DllCall( Oop* const sp, primargcount_t argCount );
	static Oop* VirtualCall( Oop* const sp, primargcount_t argCount );

	// The primitive that starts an overlapped call to a function in a DLL. The
	// calling process waits until the call returns, while others run.
	static Oop* OverlappedDllCall( Oop* const sp, primargcount_t argCount );

	// The call itself of an overlapped call, on the overlapped call's own thread, with that
	// thread's copy of the interpreter registers
	static Oop* CallOverlapped( St::CompiledMethod* method, argcount_t argCount, OverlappedCall* overlapped, Registers* context );

private:
	// Convert the arguments, call the function and answer its result (the new
	// stack pointer), or a failure code. isVirtual is true for a virtual
	// function, which returns structures as C++ member functions do.
	static Oop* Call( FARPROC proc, argcount_t argCount, ExtCall::ExternalMethodDescriptor* descriptor, St::CompiledMethod* method, Registers* context, OverlappedCall* overlapped, bool isVirtual );

	// Look up the descriptor's function in the receiver's library, and cache
	// its address (ProcAddressCache). Answers nullptr if the library doesn't
	// have it.
	static FARPROC ProcAddress( ExtCall::ExternalMethodDescriptor* descriptor, LibraryOte* oteReceiver );
};
