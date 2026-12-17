#pragma once

// CallIn.h: calls from outside into Smalltalk (CallIn.cpp): message sends from the VM's C++ code (Perform...), the
// window procedure of the image's windows, the entry point of the image's callback thunks (GenericCallback), and the
// shared vtable of all Smalltalk COM objects (VirtualCallback). Each call-in pushes its arguments on the active
// process' stack and runs the interpreter (Callback) until Smalltalk returns from the callback, or unwinds it.
// Calls from other threads are passed to the main thread through the VM's window (WindowBridge). CallIn works on the
// interpreter's registers and stack, so it is a friend of Interpreter.
// Part of VirtualMachine, which owns it (VirtualMachine::Current().Calls()).
// The entry points that Windows, the COM thunks and the image call (WndProc, GenericCallback, VirtualCallback, the
// exception filter) are static, and find the CallIn through the VM.

#include "Interpreter.h"

struct VtableThunk;
struct CallbackArgs;
struct CallbackContext;

class CallIn
{
public:
	CallIn() = default;
	CallIn( const CallIn& ) = delete;
	CallIn& operator=( const CallIn& ) = delete;

	// Count the processes waiting to exit a callback (after the image has been loaded)
	void Initialize();

	// Build and free the shared COM vtable's thunks (which jump to CallInVtableEntry), and fill in the exported
	// Vtable (ImageExports.h)
	void InitializeVtable();
	void DestroyVtable();

	// Send a message from C++. These may raise the callback unwind exception, as well as stack and object table
	// overflow access violations, so they must be called in a __try block filtered by CallbackExceptionFilter.
	Oop Perform( Oop receiver, SymbolOte* selector );
	Oop PerformWith( Oop receiver, SymbolOte* selector, Oop arg );
	Oop PerformWithWith( Oop receiver, SymbolOte* selector, Oop arg1, Oop arg2 );
	Oop PerformWithWithWith( Oop receiver, SymbolOte* selector, Oop arg1, Oop arg2, Oop arg3 );
	Oop PerformWithArguments( Oop receiver, SymbolOte* selector, Oop argArray );

	// The Symbol named name (Symbol intern:), with its reference count right. Like the above, it may raise the callback
	// unwind exception.
	SymbolOte* InternSymbol( const char* name );

	// The exception filter for the above: handles stack and object table overflows, and executes the handler when a
	// callback is unwound
	static int CallbackExceptionFilter( LPEXCEPTION_POINTERS info );

	// The window procedure of all the image's windows (dispatching is done in Smalltalk). Dolphin.exe exports it as
	// WndProc (Vm.def).
	static LRESULT CALLBACK WndProc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam );

	// A call through one of the image's callback thunks (ExternalCallback), from the entry point that Dolphin.exe
	// exports as GenericCallback (CallInGenericEntry, CallInEntries.asm). From another thread it passes the call to
	// the main thread, to GenericCallbackMain.
	static LRESULT GenericCallback( SmallInteger id, CallbackArgs* args );
	static LRESULT GenericCallbackMain( SmallInteger id, CallbackArgs* args );

	// A call through the shared vtable (from CallInVtableEntry, CallInEntries.asm); offset is the vtable slot, and
	// the first argument is the Smalltalk COM object (ComThunk, StExternal.h). From another thread it passes the call
	// to the main thread, to VirtualCallbackMain.
	static LRESULT VirtualCallback( SmallInteger offset, CallbackArgs* args );
	static LRESULT VirtualCallbackMain( SmallInteger offset, CallbackArgs* args );

	// If slot is one of the first four argument slots of a callback that is running, the copy of the XMM register
	// that passed a floating point argument in that position (CallbackArgs.h); else nullptr
	const double* FloatArgument( const void* slot ) const;

	// The primitives that return from and unwind a callback (CallbackPrimitives)
	Oop* ReturnFromCallback( Oop* const sp );
	Oop* UnwindCallback( Oop* const sp );

private:
	// Run the interpreter on a message already pushed (receiver and argCount arguments) until Smalltalk returns from
	// the callback, and answer the result (with a reference count). Throws SE_VMCALLBACKUNWIND.
	Oop Callback( SymbolOte* selector, argcount_t argCount );
	int CallbackTerminationFilter( const LPEXCEPTION_POINTERS info, const CallbackContext& callback );
	static void ReturnValueTo( Oop resultPointer, Oop contextPointer );

	static SemaphoreOte* PendingCallbacksPointer();
	static St::Semaphore* PendingCallbacks();
	static size_t CountPendingCallbacks();
	// A callback has completed: wake the processes waiting to exit theirs
	void WakePendingCallbacks();

	// The results of a window procedure and of a callback, as Windows wants them
	static LRESULT LResultFromOop( Oop objectPointer, HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam );
	static LRESULT CallbackResultFromOop( Oop objectPointer );
	static LRESULT LResultFromBytes( Ote* ote );

	// The innermost callback that is running, linked to the outer ones, or null
	CallbackContext* m_currentCallback = nullptr;
	// The number of the last callback started, which is its cookie
	SmallInteger m_lastCookie = 0;
	// The number of failed callback exits pending
	size_t m_callbacksPending = 0;
	VtableThunk* m_thunks = nullptr;
	// The arguments of the innermost running callback, linked to the outer ones
	CallbackArgs* m_callbackArgs = nullptr;
};
