// CallIn.cpp: calls from outside into Smalltalk (CallIn.h)

#include "pch.h"
#include "Ist.h"

#include "Interpreter.h"
#include "CallIn.h"
#include "CallbackArgs.h"
#include "ProcessScheduler.h"
#include "VirtualMachine.h"
#include "ImageExports.h"
#include "AsyncEvents.h"
#include "Diagnostics.h"
#include "CrashDump.h"
#include "WindowBridge.h"
#include "VirtualMachine.h"
#include "ObjectMemory.h"
#include "VmException.h"

// Smalltalk classes
#include "StArray.h"
#include "StLargeInteger.h"
#include "StExternal.h"
#include "ObjectPrinter.h"

using namespace St;

///////////////////////////////////////////////////////////////////////////////
// Virtual function call-in tables


// The common entry point of the vtable's thunks (CallInEntries.asm), which
// calls CallInVirtualCallback with the slot and the arguments
extern "C" void CallInVtableEntry();

extern "C" LRESULT CallInVirtualCallback( uint32_t offset, CallbackArgs* args )
{
	return CallIn::VirtualCallback( static_cast<SmallInteger>( offset ), args );
}

// Called by the entry point of the image's callback thunks (CallInEntries.asm)
// with the callback's id and the arguments
extern "C" LRESULT CallInGenericCallback( uint32_t id, CallbackArgs* args )
{
	return CallIn::GenericCallback( static_cast<SmallInteger>( id ), args );
}

// A callback that is running: a local variable of Callback, the function that runs it
struct CallbackContext {
	// Where the callback return primitive jumps to
	jmp_buf jumpBuffer;
	// The SmallInteger, not zero, that identifies the callback to the image. It is an argument of the callback's
	// message, and the image passes it back to the primitives that return from and unwind the callback.
	Oop cookie;
	Process* process;
	CallbackContext* outer;
};

#pragma pack( push, 1 )

// The code of one slot of the shared vtable
struct VtableThunk {
	uint8_t movEax = 0xB8; // mov eax, id
	uint32_t id;
	uint8_t jmp[ 6 ] = { 0xFF, 0x25, 0, 0, 0, 0 }; // jmp qword ptr [rip+0], to the address that follows
	void* entryPoint;
};

#pragma pack( pop )

////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Callback entry point. Executes until a callback exit primitive is executed from Smalltalk

void CallIn::ReturnValueTo( Oop resultPointer, Oop contextPointer )
{
	if( Interpreter::m_registers.m_pActiveFrame->m_caller == contextPointer )
		Interpreter::ReturnValueToCaller( resultPointer, contextPointer );
	else
		Interpreter::NonLocalReturnValueTo( resultPointer, contextPointer );
}

// Private - common part of perform callback routines
Oop CallIn::Callback( SymbolOte* selector, argcount_t argCount ) /* throws SE_VMCALLBACKUNWIND */
{
	// Interpreter::CheckReferences();

	assert( IntegerValueOf( Interpreter::m_registers.m_pActiveFrame->m_ip ) < 4096 );

	// We use this to see if Smalltalk is attempting to exit from callbacks out of sync (because of Process
	// switches in the Smalltalk - e.g. Process1 receives a callback
	Process* callbackProcess = Interpreter::ActualActiveProcess();

	// Increase the callback depth
	callbackProcess->IncrementCallbackDepth();

	Oop returnFrame = /*(Oop volatile)*/ Interpreter::m_registers.ActiveFrameOop();
	MethodOte* savedNewMethod = /*(Ote* volatile)*/ Interpreter::m_registers.m_oopNewMethod;

#ifdef _DEBUG
	Registers savedContext = Interpreter::m_registers;
	savedContext.m_stackPointer = Interpreter::m_registers.m_stackPointer - argCount;

	int lastTrace = ExecutionTrace::Level();
	if( static_cast<unsigned>( ExecutionTrace::Level() ) < 2 )
		ExecutionTrace::SetLevel( 0 );
#endif

	Oop retVal;

	CallbackContext callback;
	// It only has to differ from the cookies of the callbacks that are still running
	m_lastCookie = m_lastCookie == MaxSmallInteger ? 1 : m_lastCookie + 1;
	callback.cookie = IntegerObjectOf( m_lastCookie );
	callback.process = callbackProcess;
	callback.outer = m_currentCallback;

#pragma warning( push )
#pragma warning( disable : 4611 ) // interaction between '_setjmp' and C++ object destruction is non-portable
	int nExitCode = setjmp( callback.jumpBuffer );
#pragma warning( pop )

	switch( nExitCode ) {
	case 0:
		m_currentCallback = &callback;

		Interpreter::m_registers.Push( callback.cookie );

		// Using Win32 structured exception handling here NOT C++, for performance reasons, and
		// because we need a resumption capability
		__try {
			// N.B. This could cause a process switch if an async. signal is waiting for a higher priority
			// process, therefore the activeFrame() and process may not be those which are going to process
			// our callback.
			Interpreter::SendSelectorArgumentCount( selector, argCount + 1 );

#ifdef _DEBUG
			Oop callbackFrameOop;
			Process* pActive = Interpreter::m_registers.m_pActiveProcess;
			if( callbackProcess == pActive )
				callbackFrameOop = Interpreter::m_registers.ActiveFrameOop();
			else {
				callbackFrameOop = callbackProcess->SuspendedFrame();
			}

			// ExecutionTrace::SetLevel( 1 );
			StackFrame* pCallbackFrame = callbackProcess->FrameAt( callbackFrameOop );
			if( ExecutionTrace::Level() ) {
				Trace().lock();
				Trace() << L"C entrypoint at context ";
				PrintFrame( Trace(), callbackProcess, callbackProcess->FrameAt( returnFrame ) );
				Trace() << L", frame ";
				PrintFrame( Trace(), callbackProcess, pCallbackFrame );
				Trace() << std::endl;
				Trace().unlock();
			}

			ASSERT( !pCallbackFrame->IsBlockFrame() );
			ASSERT( pCallbackFrame->m_caller == returnFrame || ( pCallbackFrame->m_method->m_location->m_selector == Pointers.vmiSelector && callbackProcess->FrameAt( pCallbackFrame->m_caller )->m_caller == returnFrame ) );
#endif

			// Invoke asembler byte code loop in a handler which can detect and
			// handle GP and FP faults in primitives.
			Interpreter::Interpret();
		} __except( CallbackTerminationFilter( GetExceptionInformation(), callback ) ) {
			// All stuff we used to do in here now done after switch statement
		}

		break;

	case static_cast<int>( VmExceptions::CallbackExit ):
		// This callback has ended
		m_currentCallback = callback.outer;
		WakePendingCallbacks();
		break;

	case static_cast<int>( VmExceptions::CallbackUnwind ):
	default:
		return Oop( Pointers.Nil );
	}

	// We received a callback exit exception - i.e. the SUCCESSFULL completion of a callback
	retVal = Interpreter::m_registers.PopTop();

	ASSERT( IsIntegerObject( retVal ) || !( FromOop<Ote*>( retVal )->IsFree() ) );

	// This will restore all interpreter registers except m_oopNewMethod;
	ReturnValueTo( retVal, returnFrame );

	Interpreter::m_registers.m_oopNewMethod = savedNewMethod;

#ifdef _DEBUG
	if( ExecutionTrace::Level() < 2 )
		ExecutionTrace::SetLevel( lastTrace );
	ASSERT( Interpreter::ActualActiveProcess() == callbackProcess );
	ASSERT( returnFrame == Interpreter::m_registers.ActiveFrameOop() );
	ASSERT( IntegerValueOf( Interpreter::m_registers.m_pActiveFrame->m_ip ) < 1024 );
	ASSERT( IsIntegerObject( retVal ) || !( FromOop<Ote*>( retVal )->IsFree() ) );

	// ASSERT(!memcmp(&savedContext, &Interpreter::m_registers, sizeof(Registers)));
#endif

	// Must CountUp to prevent it being GC'd since it is no longer ref'd from the stack
	VERIFY( retVal == Interpreter::m_registers.PopAndCountUp() );
	return retVal;
}

// Exception filter to look for callback unwinds and exits. The former execute the handler
// thus terminating the callback (if the callback exit request is in sequence), the latter
// unwind the callback, but continue out from the callback method to an outer handler
// (which will be the enclosing callback handlers, and eventually the main interpreter handler
// or a wnd proc handler).
int CallIn::CallbackTerminationFilter( LPEXCEPTION_POINTERS info, const CallbackContext& callback )
{
	EXCEPTION_RECORD* pExRec = info->ExceptionRecord;

	switch( static_cast<VmExceptions>( pExRec->ExceptionCode ) ) {
	case VmExceptions::CallbackExit: {
		// Its a callback exception, now lets see if its in sync.
		if( callback.process == Interpreter::ActualActiveProcess() ) {
			// Allow any pending callback exits to retry - we only signal the semaphore if necessary to avoid
			// building up a huge number of excess signals, and to avoid the overhead.
			WakePendingCallbacks();
			return EXCEPTION_EXECUTE_HANDLER; // In sync., exit this callback returning value atop the stack
		} else {
			// Note: The primitive which raised the callback termination exception will
			// increment the count of pending (failed) callback exits so that on the next
			// successful callback, the appropriate number of signals will be sent to the pending
			// callbacks semaphore.
			return EXCEPTION_CONTINUE_EXECUTION; // Out of sync. continue and fail primitiveCallbackReturn
		}
		break;
	}
	case VmExceptions::CallbackUnwind: // N.B. Similar, but subtly different (we continue the search)
	{
		// Its a callback unwind, now lets see if its in sync.
		if( callback.process == Interpreter::ActualActiveProcess() ) {
			// This callback has ended
			m_currentCallback = callback.outer;

			// Allow any pending callback exits to retry
			WakePendingCallbacks();
			ASSERT( FromOop<SchedulerOte*>( *Interpreter::m_registers.m_stackPointer ) == ProcessScheduler::SchedulerPointer() );
			return EXCEPTION_CONTINUE_SEARCH;
		} else {
			// This unwind must wait its turn as there are other pending callback exits
			// above it.

			// Note: The primitive which raised the callback termination exception will
			// increment the count of pending (failed) callback exits so that on the next
			// successful callback, the appropriate number of signals will be sent to the pending
			// callbacks semaphore.
			return EXCEPTION_CONTINUE_EXECUTION; // Out of sync. continue and fail primitiveCallbackReturn
		}
		break;
	}
	}

	return EXCEPTION_CONTINUE_SEARCH; // Not a callback exit (successful unwind or other)
}

SemaphoreOte* CallIn::PendingCallbacksPointer()
{
	return ProcessScheduler::Scheduler()->m_pendingReturns;
}

Semaphore* CallIn::PendingCallbacks()
{
	return PendingCallbacksPointer()->m_location;
}

size_t CallIn::CountPendingCallbacks()
{
	const Semaphore* pendingReturns = PendingCallbacks();

	const ProcessOte* nil = reinterpret_cast<ProcessOte*>( Pointers.Nil.get() );
	const ProcessOte* oteLink = pendingReturns->m_firstLink;
	size_t count = 0;

	while( oteLink != nil ) {
		_ASSERTE( oteLink->m_oteClass == Pointers.ClassProcess );
		const Process* proc = oteLink->m_location;
		count++;
		oteLink = proc->Next();
	}
	return count;
}

// A callback has completed - wake ALL the processes waiting for callback exits (we do this to
// guarantee we wake the next one, and because it is very unlikely that there will be even one).
void CallIn::WakePendingCallbacks()
{
	// We cannot get in here unless the current active process is the callback process

	Process* process = Interpreter::ActualActiveProcess();

	process->DecrementCallbackDepth();

	SemaphoreOte* pendingSemOop = PendingCallbacksPointer();
	while( m_callbacksPending ) {
		VirtualMachine::Current().Events().Signal( pendingSemOop );
		m_callbacksPending--;
		// char buf[256];
		// sprintf(buf, "Signalling callback semaphore (%u signals, %u total)\n", m_qAsyncSignals.Count(), m_nAsyncPending);
		// OutputDebugString(buf);
	}
}

// Public methods for performing callbacks
Oop CallIn::Perform( Oop receiver, SymbolOte* selector ) /* throws SE_VMCALLBACKUNWIND */
{
	Interpreter::m_registers.PushObject( (Ote*) Pointers.Scheduler );
	Interpreter::m_registers.PushUnknown( receiver );
	Interpreter::m_registers.PushObject( (Ote*) selector );
	return Callback( Pointers.callbackPerformSymbol, 2 );
}

Oop CallIn::PerformWith( Oop receiver, SymbolOte* selector, Oop arg ) /* throws SE_VMCALLBACKUNWIND */
{
	Interpreter::m_registers.PushObject( (Ote*) Pointers.Scheduler );
	Interpreter::m_registers.PushUnknown( receiver );
	Interpreter::m_registers.PushObject( (Ote*) selector );
	Interpreter::m_registers.PushUnknown( arg );
	return Callback( Pointers.callbackPerformWithSymbol, 3 );
}

Oop CallIn::PerformWithWith( Oop receiver, SymbolOte* selector, Oop arg1, Oop arg2 ) /* throws SE_VMCALLBACKUNWIND */
{
	Interpreter::m_registers.PushObject( (Ote*) Pointers.Scheduler );
	Interpreter::m_registers.PushUnknown( receiver );
	Interpreter::m_registers.PushObject( (Ote*) selector );
	Interpreter::m_registers.PushUnknown( arg1 );
	Interpreter::m_registers.PushUnknown( arg2 );
	return Callback( Pointers.callbackPerformWithWithSymbol, 4 );
}

Oop CallIn::PerformWithWithWith( Oop receiver, SymbolOte* selector, Oop arg1, Oop arg2, Oop arg3 ) /* throws SE_VMCALLBACKUNWIND */
{
	Interpreter::m_registers.PushObject( (Ote*) Pointers.Scheduler );
	Interpreter::m_registers.PushUnknown( receiver );
	Interpreter::m_registers.PushObject( (Ote*) selector );
	Interpreter::m_registers.PushUnknown( arg1 );
	Interpreter::m_registers.PushUnknown( arg2 );
	Interpreter::m_registers.PushUnknown( arg3 );
	return Callback( Pointers.callbackPerformWithWithWithSymbol, 5 );
}

Oop CallIn::PerformWithArguments( Oop receiver, SymbolOte* selector, Oop anArray ) /* throws SE_VMCALLBACKUNWIND */
{
	Interpreter::m_registers.PushObject( (Ote*) Pointers.Scheduler );
	Interpreter::m_registers.PushUnknown( receiver );
	Interpreter::m_registers.PushObject( (Ote*) selector );
	ASSERT( ObjectMemory::FetchClassOf( anArray ) == Pointers.ClassArray );
	Interpreter::m_registers.PushUnknown( anArray );
	return Callback( Pointers.callbackPerformWithArgumentsSymbol, 3 );
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
//

LRESULT CallIn::LResultFromOop( Oop objectPointer, HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam )
{
	if( IsIntegerObject( objectPointer ) )
		// The result is a SmallInteger (the most common answer we hope)
		return IntegerValueOf( objectPointer );

	Ote* ote = FromOop<Ote*>( objectPointer );
	if( ote->IsBytes() ) {
		LRESULT lResult = LResultFromBytes( ote );
		ote->CountDown();
		return lResult;
	}

	TraceFormatted(
		L"WndProc: Non-LRESULT value returned for MSG(hwnd:%p, msg:%u, wParam:%x, lParam:%x)\n",
		hWnd,
		uMsg,
		wParam,
		lParam );

	ote->CountDown();

	// Non-LRESULT returned, so do the only thing possible - call the default window procedure
	return ::DefWindowProc( hWnd, uMsg, wParam, lParam );
}

// Common window procedure for all Dolphin Windows (dispatching handled in Smalltalk)
LRESULT CALLBACK CallIn::WndProc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam )
{
// Interpreter::CheckReferences();
#ifdef _DEBUG
	if( IntegerValueOf( Interpreter::m_registers.m_pActiveFrame->m_ip ) > 1024 )
		__debugbreak();
#endif

	VirtualMachine::Current().Sampler().ResetPollCounter();

	LRESULT lResult;

	__try {
		// N.B. All allocation and pushing must be performed within the try
		// block in case either stack or object table overflow occurs,
		// and we must not pass exceptions back over the window process
		// boundary as the originator could be a send message in non-Smalltalk
		// code.

#ifdef _DEBUG
		// Registers savedContext = Interpreter::m_registers;
#endif

		// Dispatch to Smalltalk
		Interpreter::m_registers.PushObject( Pointers.Dispatcher );
		Interpreter::m_registers.PushUintPtr( (uintptr_t) hWnd );
		Interpreter::m_registers.PushUint32( uMsg );
		Interpreter::m_registers.PushUintPtr( wParam );
		Interpreter::m_registers.PushIntPtr( lParam ); // LPARAM is signed

		VirtualMachine::Current().Events().DisableInterrupts( true );
		Oop lResultOop = VirtualMachine::Current().Calls().Callback( Pointers.wndProcSelector, 4 );

#ifdef _DEBUG
		// Sanity check - remember that activeContext may be unwind block if error occurred
		// if (savedActiveContext == activeContext)
		{
			// ASSERT(!memcmp(&savedContext, &Interpreter::m_registers, sizeof(Registers)));
		}
#endif

		// Decode result
		lResult = LResultFromOop( lResultOop, hWnd, uMsg, wParam, lParam );
	} __except( CallbackExceptionFilter( GetExceptionInformation() ) ) {
		// N.B. CallbackExceptionFilter() catches SE_VMCALLBACKUNWIND exceptions
		// and passes them to this handler

		lResult = 0;

		// Answer some default return value appropriate for the window message
		switch( uMsg ) {
		case WM_CREATE:
			// Fail creation
			lResult = -1;
			break;

		case WM_PAINT:
			// We don't want to get the paint again, so just validate it
			::ValidateRect( hWnd, NULL );
			break;

		default:
			// lResult = ::DefWindowProc(hWnd, uMsg, wParam, lParam);
			break;
		}

#ifdef _DEBUG
		{
			TraceFormatted( L"WARNING: Unwinding WndProc(%#x, %d, %d, %d) ret: %d\n",
				hWnd, uMsg, wParam, lParam, lResult );
		}
#endif
	}

	// On exit from WndProc, interrupts are always enabled
	VirtualMachine::Current().Events().DisableInterrupts( false );
	return lResult;
}

///////////////////////////////////////////////////////////////////////////////
// Exception filter for uses of the Callback() routine. Handles memory errors due to
// OT/process stack overflow, and passes control to the user defined exception handler
// should an unwind occur. This is the handler which actually unwinds a callback when
// SE_VMCALLBACKUNWIND is thrown, and is an outer handler within which the Callback()
// function is called.

int CallIn::CallbackExceptionFilter( LPEXCEPTION_POINTERS info )
{
	EXCEPTION_RECORD* pExRec = info->ExceptionRecord;
	switch( pExRec->ExceptionCode ) {
	case static_cast<DWORD>( VmExceptions::CallbackUnwind ):
		// Abnormal exit from callback (unwind not return)
		Interpreter::ResizeActiveProcess();
		return EXCEPTION_EXECUTE_HANDLER;

	case STATUS_NO_MEMORY:
		return Interpreter::OutOfMemory( info );

	case EXCEPTION_ACCESS_VIOLATION:
		// Handle errors due to stack/OT overflow
		return Interpreter::MemoryExceptionFilter( info );

	default:
		return EXCEPTION_CONTINUE_SEARCH;
	}
}

LRESULT CallIn::GenericCallbackMain( SmallInteger id, CallbackArgs* args )
{
	CallIn& calls = VirtualMachine::Current().Calls();
	LRESULT result;
	args->outer = calls.m_callbackArgs;
	calls.m_callbackArgs = args;
	__try {
		__try {
			// All accesses to stack/OT allocations must be inside the
			// MemoryExceptionFilter to implement stack and OT growth-on-demand
			Interpreter::m_registers.PushObject( (Ote*) Pointers.Scheduler );
			Interpreter::m_registers.PushSmallInteger( id );
			// The address of the arguments, which Smalltalk reads with the callback's descriptor (PushArgsAt)
			Interpreter::m_registers.PushUintPtr( reinterpret_cast<uintptr_t>( args->slots ) );
			Oop oopAnswer = calls.Callback( Pointers.genericCallbackSelector, 2 );
			result = CallbackResultFromOop( oopAnswer );
		} __except( CallbackExceptionFilter( GetExceptionInformation() ) ) {
#ifdef _DEBUG
			CrashDump::TraceStatus( L"WARNING: Unwinding GenericCallback(%d, %p)", id, args->slots );
#endif
			result = 0;
		}
	} __finally {
		calls.m_callbackArgs = args->outer;
	}

	return result;
}

///////////////////////////////////////////////////////////////////////////////
// GenericCallback is the routine used for constructing function pointers for passing to external
// libraries as callback functions.
LRESULT CallIn::GenericCallback( SmallInteger id, CallbackArgs* args )
{
	LRESULT result;
	// We must perform this all inside our standard SEH catcher to handle the stack/OT overflows etc
	// As we have entered from an external function
	if( GetCurrentThreadId() != Interpreter::MainThreadId() )
		result = SendMessage( VirtualMachine::Current().Windows().VmWindow(), static_cast<UINT>( WindowBridge::VmMessage::SyncCallback ), static_cast<WPARAM>( id ), reinterpret_cast<LPARAM>( args ) );
	else
		result = GenericCallbackMain( id, args );

	return result;
}

LRESULT CallIn::LResultFromBytes( Ote* ote )
{
	// A LargeInteger (or another byte object) of 4 bytes, sign extended, or of
	// 8, or the low 8 bytes of a larger one (a positive LargeInteger up to 64
	// bits has 12)
	const size_t size = ote->BytesSize();
	const uint32_t* digits = reinterpret_cast<const uint32_t*>( ote->m_location );
	if( size < sizeof( uint64_t ) )
		return size < sizeof( uint32_t ) ? 0 : static_cast<LRESULT>( static_cast<int32_t>( digits[ 0 ] ) );
	return static_cast<LRESULT>( static_cast<uint64_t>( digits[ 0 ] ) | ( static_cast<uint64_t>( digits[ 1 ] ) << 32 ) );
}

LRESULT CallIn::CallbackResultFromOop( Oop objectPointer )
{
	if( IsIntegerObject( objectPointer ) )
		// The result is a SmallInteger (the most common answer we hope)
		return IntegerValueOf( objectPointer );

	Ote* ote = FromOop<Ote*>( objectPointer );
	if( ote->IsBytes() ) {
		LRESULT lResult = LResultFromBytes( ote );
		// Remove the ref. added by Callback()
		ote->CountDown();
		return lResult;
	} else if( ote->IsNil() )
		return 0;

#ifdef _DEBUG
	Trace() << L"WARNING: Returned non-Integer object from callback: " << ote << std::endl;
	CrashDump::TraceStatus( L"WARNING: Returned non-Integer object from callback" );
#else
	tracelock lock( Trace() );
	TraceFormatted( L"WARNING: Returned non-Integer object from callback\n" );
#endif

	ote->CountDown();

	return 0; // The best we can do is to answer 0
}

Oop* CallIn::ReturnFromCallback( Oop* const sp )
{
	// Raise a special exception caught by the callback entry point routine - the result will still be on top
	// of the stack

	// Don't want to do anything if callbackDepth = 0
	if( Interpreter::m_registers.m_pActiveProcess->m_callbackDepth != ZeroPointer ) {
		Oop callbackCookie = *sp;

		// IP already saved down - if we succeed in returning, we want to pop the arg
		Interpreter::m_registers.m_stackPointer = sp - 1;

		// Is it current callback ?
		if( m_currentCallback != nullptr && callbackCookie == m_currentCallback->cookie ) {
			assert( Interpreter::ActualActiveProcess() == m_currentCallback->process );
			longjmp( m_currentCallback->jumpBuffer, static_cast<int>( VmExceptions::CallbackExit ) );

			// Can't get here
			__assume( false );
		} else {
			// Passed zero?
			if( callbackCookie == ZeroPointer ) {
				// I don't think this is used any more. The cookie will always be non-zero

				::RaiseException( static_cast<DWORD>( VmExceptions::CallbackExit ), 0, 1, reinterpret_cast<const ULONG_PTR*>( &callbackCookie ) );

				// Push the cookie argument back on the stack
				*( sp + 1 ) = callbackCookie;

				// The exception filter will specify continued execution if the current active process is not the
				// process active when the last callback was entered, so we fail the primitive.The backup Smalltalk
				// will yield and recursively try again
			}

			m_callbacksPending++; // record that callbacks are waiting to exit
			return Primitive::Failure( _PrimitiveFailureCode::Retry );
		}

	} else {
		return Primitive::Failure( _PrimitiveFailureCode::NoCallbackActive );
	}
}

Oop* CallIn::UnwindCallback( Oop* const sp )
{
	// Don't want to do anything if callbackDepth = 0
	if( Interpreter::m_registers.m_pActiveProcess->m_callbackDepth != ZeroPointer ) {
		Oop callbackCookie = *sp;

		// IP already saved down - if we succeed in unwindind, we want to pop the arg
		Interpreter::m_registers.m_stackPointer = sp - 1;

		// Is it current callback ?
		if( callbackCookie == ZeroPointer || ( m_currentCallback != nullptr && callbackCookie == m_currentCallback->cookie ) ) {
			::RaiseException( static_cast<DWORD>( VmExceptions::CallbackUnwind ), 0, 1, reinterpret_cast<const ULONG_PTR*>( &callbackCookie ) );

			// Note that the exception handler never executes handler, but may return here(if not continues search)

			// Push the cookie argument back on the stack
			*( sp + 1 ) = callbackCookie;

			// The exception filter will specify continued execution if the current active process is not the
			// process active when the last callback was entered, so we fail the primitive.The backup Smalltalk
			// will yield and recursively try again
		}

		// Fail and try again as this was not current callback - record that callbacks are waiting to exit
		m_callbacksPending++;
		return Primitive::Failure( _PrimitiveFailureCode::Retry );
	}

	return Primitive::Failure( _PrimitiveFailureCode::NoCallbackActive );
}

///////////////////////////////////////////////////////////////////////////////
// Virtual function call-ins

LRESULT CallIn::VirtualCallback( SmallInteger offset, CallbackArgs* args )
{
	LRESULT result;
	// We must perform this all inside our standard SEH catcher to handle the stack/OT overflows etc
	// As we have entered from an external function
	if( GetCurrentThreadId() != Interpreter::MainThreadId() )
		result = SendMessage( VirtualMachine::Current().Windows().VmWindow(), static_cast<UINT>( WindowBridge::VmMessage::SyncVirtual ), static_cast<WPARAM>( offset ), reinterpret_cast<LPARAM>( args ) );
	else
		result = VirtualCallbackMain( offset, args );

	return result;
}

LRESULT CallIn::VirtualCallbackMain( SmallInteger offset, CallbackArgs* args )
{
	// We must perform this all inside our standard SEH catcher to handle the stack/OT overflows etc
	// and also to handle unwinds
	CallIn& calls = VirtualMachine::Current().Calls();
	LRESULT result;
	args->outer = calls.m_callbackArgs;
	calls.m_callbackArgs = args;
	__try {
		__try {
			Interpreter::m_registers.PushObject( (Ote*) Pointers.Scheduler );
			Interpreter::m_registers.PushSmallInteger( offset + 1 ); // Smalltalk expects 1-based index
			// The first argument is the COM object (this)
			::ComThunk* thisPtr = reinterpret_cast<::ComThunk*>( args->slots[ 0 ] );
			Interpreter::m_registers.PushSmallInteger( thisPtr->id );
			Interpreter::m_registers.PushSmallInteger( thisPtr->subId );
			// The address of the other arguments, which follow it
			Interpreter::m_registers.PushUintPtr( reinterpret_cast<uintptr_t>( args->slots + 1 ) );
			Oop oopAnswer = calls.Callback( Pointers.virtualCallbackSelector, 4 );
			result = CallbackResultFromOop( oopAnswer );
		} __except( CallbackExceptionFilter( GetExceptionInformation() ) ) {
			Trace() << L"WARNING: Unwinding VirtualCallback(" << std::dec << offset << L',' << args->slots << L')' << std::endl;
			result = static_cast<uintptr_t>( E_UNEXPECTED );
		}
	} __finally {
		calls.m_callbackArgs = args->outer;
	}

	return result;
}

const double* CallIn::FloatArgument( const void* slot ) const
{
	for( const CallbackArgs* args = m_callbackArgs; args != nullptr; args = args->outer ) {
		const uint64_t* p = static_cast<const uint64_t*>( slot );
		if( p >= args->slots && p < args->slots + std::size( args->xmm ) )
			return &args->xmm[ p - args->slots ];
	}
	return nullptr;
}

void CallIn::InitializeVtable()
{
	static_assert( sizeof( VtableThunk ) == 19 );

	m_thunks = static_cast<VtableThunk*>( ::VirtualAlloc( NULL, VtableSize * sizeof( VtableThunk ), MEM_COMMIT, PAGE_READWRITE ) );
	if( m_thunks == nullptr ) {
		::RaiseException( STATUS_NO_MEMORY, EXCEPTION_NONCONTINUABLE, 0, nullptr );
		return;
	}

	for( auto i = 0u; i < VtableSize; i++ ) {
		Vtable[ i ] = new( &m_thunks[ i ] ) VtableThunk;
		m_thunks[ i ].id = i;
		m_thunks[ i ].entryPoint = reinterpret_cast<void*>( &CallInVtableEntry );
	}

	DWORD dwOldProtect;
	VERIFY( ::VirtualProtect( m_thunks, VtableSize * sizeof( VtableThunk ), PAGE_EXECUTE_READ, &dwOldProtect ) );
	VERIFY( FlushInstructionCache( GetCurrentProcess(), m_thunks, VtableSize * sizeof( VtableThunk ) ) );
}

void CallIn::DestroyVtable()
{
	// When specifying MEM_RELEASE, must pass 0 as the size
	VERIFY( ::VirtualFree( m_thunks, /*VtableSize*sizeof(VtableThunk)*/ 0, MEM_RELEASE ) );
	m_thunks = NULL;
}

// Symbol result has correct ref. count
SymbolOte* CallIn::InternSymbol( const char* name ) /* throws SE_VMCALLBACKUNWIND */
{
	// Run some Smalltalk code in the interpreter's current context
	// to intern the symbol (Symbol intern: aString)
	//

	Interpreter::m_registers.PushObject( (Ote*) Pointers.ClassSymbol );
	Interpreter::m_registers.PushNewObject( (Ote*) Utf8String::New( name ) );
	SymbolOte* symbolPointer = FromOop<SymbolOte*>( Callback( Pointers.InternSelector, 1 ) );
	ASSERT( symbolPointer->m_oteClass == Pointers.ClassSymbol );
	ASSERT( symbolPointer->m_count > 1 );
	ASSERT( symbolPointer->IsNullTerminated() );
	// Since it is a symbol, we don't need the extra ref. added by callback
	// and this won't cause it to be added to the Zct (see previous assertion)
	symbolPointer->CountDown();
	return symbolPointer;
}


void CallIn::Initialize()
{
	// Set the callback pending count correctly to take account of any processes that were waiting
	// on the pendingReturns Semaphore when the image was saved.
	m_callbacksPending = CountPendingCallbacks();
}
