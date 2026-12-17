/******************************************************************************

	File: OverlappedCall.cpp

	Description:

	Overlapped external calls, each run on a thread of its own.

******************************************************************************/

#include "pch.h"
#include "Ist.h"
#include "GarbageCollector.h"

#include "Interpreter.h"
#include "ExternalCalls.h"
#include "ProcessScheduler.h"
#include "AsyncEvents.h"
#include "VirtualMachine.h"
#include "StExternal.h"
#include "VmException.h"
#include "StByteArray.h"

#include "OverlappedCall.h"
#include "ExceptionInfo.h"
#include "CrashDump.h"
#include "ObjectPrinter.h"

#include <algorithm>
#include <memory>
#include <span>

using namespace St;

// Disable warning about use of SEH in conjunction with objects with destructors
#pragma warning( disable : 4509 )

///////////////////////////////////////////////////////////////////////////////
// Static data members
///////////////////////////////////////////////////////////////////////////////

std::vector<OverlappedCallPtr> OverlappedCall::s_activeCalls;

thread_local OverlappedCall* OverlappedCall::m_pThis;

// Time permitted for threads to complete before main thread gives up
// How long shutdown waits for an overlapped call thread to terminate (ms)
constexpr DWORD s_dwTerminateTimeout = 500;

///////////////////////////////////////////////////////////////////////////////
// List management
///////////////////////////////////////////////////////////////////////////////

OverlappedCallPtr OverlappedCall::GetActiveProcessOverlappedCall()
{
	// We no longer have a pool (for simplicity), so just answer a new thread every time.
	// The thread will be retained for use for all subseqeunt overlapped calls from the
	// associated process.
	// The new OverlappedCall will have an initial reference of one from its
	// own thread. At the moment we have no ref. count on it.

	Process* pActiveProcess = Interpreter::ActualActiveProcess();
	OverlappedCallPtr pOverlapped( pActiveProcess->GetOverlappedCall() );
	if( !pOverlapped ) {
		ProcessOte* oteProcess = Interpreter::ActualActiveProcessPointer();
		pOverlapped = OverlappedCall::New( oteProcess );
		if( pOverlapped ) {
			pActiveProcess->SetOverlappedCall( pOverlapped.get() );
			pActiveProcess->NewOverlapSemaphore();
		}
	}

	return pOverlapped;
}

// Allocate an OverlappedCall from the pool, or create a new one if none available
OverlappedCallPtr OverlappedCall::New( ProcessOte* oteProcess )
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	OverlappedCallPtr answer( new OverlappedCall( oteProcess ) );
	s_activeCalls.push_back( answer );
	return answer;
}

///////////////////////////////////////////////////////////////////////////////
// Init and cleanup
///////////////////////////////////////////////////////////////////////////////

// Static initialization of async call support
void OverlappedCall::Initialize()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );
}

// Note that this is only called on shutdown
void OverlappedCall::TerminateThread()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	QueueTerminate();
	DWORD dwWaitRet = ::WaitForSingleObject( m_hThread, s_dwTerminateTimeout );
	dwWaitRet;

#ifdef _DEBUG
	{
		tracelock lock( Trace() );
		Trace() << GetCurrentThreadId() << L": " << *this << L" terminated (" << dwWaitRet << L")" << std::endl;
	}
#endif
}

// Static clean up async call support on shutdown
void OverlappedCall::Uninitialize()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	// Terminate all overlapped call threads. The calls are released when the
	// local vector goes.
	std::vector<OverlappedCallPtr> calls;
	calls.swap( s_activeCalls );
	for( const OverlappedCallPtr& call : calls )
		call->TerminateThread();
}

///////////////////////////////////////////////////////////////////////////////
// Static member functions
///////////////////////////////////////////////////////////////////////////////

inline Semaphore* OverlappedCall::PendingTerms()
{
	return ProcessScheduler::Scheduler()->m_pendingTerms->m_location;
}

static HANDLE NewAutoResetEvent()
{
	HANDLE hEvt = ::CreateEvent( NULL,
								 FALSE,	 // auto reset
								 FALSE,	 // initially unsignalled
								 NULL ); // unnamed
	if( !hEvt ) {
		// Unable to initialize the VM, so raise an exception
		DWORD dwErr = ::GetLastError();
		::RaiseException( HRESULT_FROM_WIN32( dwErr ), EXCEPTION_NONCONTINUABLE, 0, NULL );
	}
	return hEvt;
}

void OverlappedCall::OnCompact()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	// A compact is in progress, we need to ask the ObjectMemory to update
	// our instances which might have stored down process Oops (i.e. any
	// active or pending termination/completion).

#ifdef _DEBUG
	{
		tracelock lock( Trace() );
		Trace() << L"Compacting outstanding overlapped calls..." << std::endl;
	}
#endif
	for( const OverlappedCallPtr& call : s_activeCalls )
		call->Compact();
}

void OverlappedCall::Compact()
{
	assert( (Ote*) m_oteProcess != Pointers.Nil );
	GarbageCollector::UpdateOop( m_oteProcess );

#ifdef _DEBUG
	{
		tracelock lock( ThreadTrace() );
		ThreadTrace() << std::hex << GetCurrentThreadId() << L"Compacting " << *this << std::endl;
	}
#endif

	GarbageCollector::UpdateOop( m_interpContext.m_oopNewMethod );
}

OverlappedCallPtr OverlappedCall::BeginMainThreadApc( ULONG_PTR param )
{
	VirtualMachine::Current().Events().BeginApc();
	return BeginApc( param );
}

OverlappedCallPtr OverlappedCall::BeginApc( ULONG_PTR param )
{
	// Assume ref. from the APC queue, will Release() when goes out of scope
	return OverlappedCallPtr( reinterpret_cast<OverlappedCall*>( param ), adoptRef );
}

// Queue an APC to the main interpreter thread
bool OverlappedCall::QueueForInterpreter( PAPCFUNC pfnApc )
{
	AddRef(); // Reference we are about to create from main threads APC queue
	if( VirtualMachine::Current().Events().QueueApc( pfnApc, reinterpret_cast<ULONG_PTR>( this ) ) )
		return true;
	else {
		Release();
		return false;
	}
}

// Queue an APC to the overlapped call thread
bool OverlappedCall::QueueForMe( PAPCFUNC pfnApc )
{
	AddRef(); // Ref we are about to create from the APC queue
	if( m_hThread && ::QueueUserAPC( pfnApc, m_hThread, reinterpret_cast<ULONG_PTR>( this ) ) )
		return true;
	else {
		Release();
		return false;
	}
}

uint32_t OverlappedCall::AddRef()
{
	return ++m_nRefs;
}

// Deletes the call when the last reference goes
uint32_t OverlappedCall::Release()
{
	const uint32_t refs = --m_nRefs;
	if( refs == 0 )
		delete this;
	return refs;
}

///////////////////////////////////////////////////////////////////////////////
// Debug Printing

std::wostream& operator<<( std::wostream& stream, const OverlappedCall& oc )
{
	stream << L"OverlappedCall(" << &oc
		   << L", id:" << oc.m_dwThreadId
		   << L", state: " << static_cast<std::underlying_type<OverlappedCall::States>::type>( oc.m_state );
	if( oc.IsInCall() )
		stream << L", process: " << oc.m_oteProcess;
	return stream
#ifdef _DEBUG
		   << L", refs: " << oc.m_nRefs.load()
#endif
		   << L")";
}

///////////////////////////////////////////////////////////////////////////////
// Construction

OverlappedCall::OverlappedCall( ProcessOte* oteProcess ) : // Initial ref of 1 for the associated thread, released by smart pointer in ThreadMain
														   m_nRefs( 1 ),
														   m_hThread( 0 ), m_dwThreadId( 0 ),
														   m_hEvtGo( 0 ), m_hEvtCompleted( 0 ),
														   m_oteProcess( oteProcess ),
														   m_state( States::Starting ),
														   m_primitiveFailureCode( _PrimitiveFailureCode::NoError ),
														   m_pExInfo( nullptr ),
														   m_pIeeeFpRecord( nullptr )
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

#ifdef _DEBUG
	{
		tracelock lock( ThreadTrace() );
		ThreadTrace() << std::hex << GetCurrentThreadId() << L": Created " << *this << std::endl;
	}
#endif

	oteProcess->CountUp();
	Init();
}

///////////////////////////////////////////////////////////////////////////////
// Destruction

OverlappedCall::~OverlappedCall()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

#ifdef _DEBUG
	{
		tracelock lock( ThreadTrace() );
		ThreadTrace() << std::hex << GetCurrentThreadId() << L": Destroy " << *this << std::endl;
	}
#endif

	if( m_pExInfo != nullptr )
		delete m_pExInfo;
	if( m_pIeeeFpRecord != nullptr )
		_aligned_free_dbg( m_pIeeeFpRecord );
	m_pThis = nullptr;
}

///////////////////////////////////////////////////////////////////////////////
// Initialization helpers

// Start off the thread, answering whether it worked or not
bool OverlappedCall::BeginThread()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	assert( m_hThread == 0 );
	m_hThread = (HANDLE) _beginthreadex(
		/*security=*/NULL,
		/*stack_size=*/0,
		/*start_address*/ ThreadMain,
		/*arglist=*/this,
		/*initflag=*/0,
		/*thrdaddr=*/reinterpret_cast<unsigned int*>( &m_dwThreadId ) );
	return m_hThread != 0;
}

void OverlappedCall::Init()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	m_hEvtGo = NewAutoResetEvent();
	m_hEvtCompleted = NewAutoResetEvent();
	if( !BeginThread() )
		::RaiseException( STATUS_NO_MEMORY, 0, 0, NULL );
}

void OverlappedCall::Term()
{
	assert( ::GetCurrentThreadId() == m_dwThreadId );

	Free();
}

void OverlappedCall::Free()
{
	if( m_hThread != nullptr ) {
		::CloseHandle( m_hThread );
		m_hThread = nullptr;
	}

	if( m_hEvtGo != nullptr ) {
		::CloseHandle( m_hEvtGo );
		m_hEvtGo = nullptr;
	}

	if( m_hEvtCompleted != nullptr ) {
		::CloseHandle( m_hEvtCompleted );
		m_hEvtCompleted = nullptr;
	}
}

///////////////////////////////////////////////////////////////////////////////
// States changes (answers if successful)

// Forced state change. Returns previous state.
OverlappedCall::States OverlappedCall::ExchangeState( States exchange )
{
	return static_cast<States>( InterlockedExchange( reinterpret_cast<volatile LONG*>( &m_state ), static_cast<std::underlying_type<States>::type>( exchange ) ) );
}

// Conditional state change. Returns previous state.
OverlappedCall::States OverlappedCall::ExchangeState( States exchange, States comperand )
{
	return static_cast<States>( InterlockedCompareExchange( reinterpret_cast<volatile LONG*>( &m_state ),
															static_cast<std::underlying_type<States>::type>( exchange ),
															static_cast<std::underlying_type<States>::type>( comperand ) ) );
}

OverlappedCall::States OverlappedCall::BeUnwinding()
{
	return ExchangeState( States::Unwinding );
}

// Return interrupted overlapped call to Ready state. This should only be done if the OC was in the Ready state when interrupted
OverlappedCall::States OverlappedCall::BeUnwound()
{
	return ExchangeState( States::Ready, States::Unwinding );
}

///////////////////////////////////////////////////////////////////////////////
// Thread loop

DWORD OverlappedCall::WaitForRequest()
{
#ifdef _DEBUG
	{
		tracelock lock( ThreadTrace() );
		ThreadTrace() << std::hex << GetCurrentThreadId() << L": Waiting for call requests: " << *this << std::endl;
	}
#endif

	DWORD dwRet;
	while( ( dwRet = ::WaitForSingleObjectEx( m_hEvtGo, INFINITE, TRUE ) ) == WAIT_IO_COMPLETION ) {
#ifdef _DEBUG
		{
			tracelock lock( ThreadTrace() );
			ThreadTrace() << std::hex << GetCurrentThreadId() << L": Processed APCs while waiting: " << *this << std::endl;
		}
#endif
	}

	return dwRet;
}

int OverlappedCall::ProcessRequests()
{
	// This is the main loop of the background worker (overlapped call) thread
	assert( ::GetCurrentThreadId() == m_dwThreadId );

	DWORD dwRet;
	// Wait until either there is work to do - a terminate exception could be delivered in an APC,
	// so the wait is interruptable.
	while( ( dwRet = WaitForRequest() ) == WAIT_OBJECT_0 && ExchangeState( States::Calling, States::Pending ) == States::Pending ) {
#ifdef _DEBUG
		{
			tracelock lock( ThreadTrace() );
			ThreadTrace() << std::hex << GetCurrentThreadId() << L": Calling " << *m_pMethod << "; " << *this << std::endl;
		}
#endif

		PerformCall();

#ifdef _DEBUG
		{
			tracelock lock( ThreadTrace() );
			ThreadTrace() << std::hex << GetCurrentThreadId() << L": Looping; " << *this << std::endl;
		}
#endif
	}

#ifdef _DEBUG
	{
		tracelock lock( ThreadTrace() );
		ThreadTrace() << std::hex << GetCurrentThreadId() << L": Exiting (" << dwRet << L"); " << m_dwThreadId << std::endl;
	}
#endif

	// Allow it to terminate
	return dwRet;
}

int OverlappedCall::CallExceptionFilter( LPEXCEPTION_POINTERS pExInfo )
{
	// Save away details of the exception. It will be "re-raised" (actually converted to an interrupt) on the main Interpreter thread

	DWORD exceptionCode = pExInfo->ExceptionRecord->ExceptionCode;
	switch( exceptionCode ) {
	case STATUS_FLOAT_DENORMAL_OPERAND:
	case STATUS_FLOAT_DIVIDE_BY_ZERO:
	case STATUS_FLOAT_INEXACT_RESULT:
	case STATUS_FLOAT_INVALID_OPERATION:
	case STATUS_FLOAT_OVERFLOW:
	case STATUS_FLOAT_STACK_CHECK:
	case STATUS_FLOAT_UNDERFLOW:
	case STATUS_FLOAT_MULTIPLE_FAULTS:
	case STATUS_FLOAT_MULTIPLE_TRAPS:
		m_primitiveFailureCode = static_cast<_PrimitiveFailureCode>( PFC_FROM_NT( exceptionCode ) );
		_fpieee_flt( exceptionCode, pExInfo, IeeeFpHandler );
		m_oteProcess->m_location->ResetFp();
		return EXCEPTION_EXECUTE_HANDLER;

	case STATUS_INTEGER_DIVIDE_BY_ZERO:
	case STATUS_INTEGER_OVERFLOW:
	case STATUS_PRIVILEGED_INSTRUCTION:
	case STATUS_ILLEGAL_INSTRUCTION:
		CopyExceptionInfo( pExInfo );
		m_primitiveFailureCode = static_cast<_PrimitiveFailureCode>( PFC_FROM_NT( exceptionCode ) );
		return EXCEPTION_EXECUTE_HANDLER;

	case STATUS_STACK_OVERFLOW:
		CopyExceptionInfo( pExInfo );
		m_primitiveFailureCode = _PrimitiveFailureCode::StackOverflow;
		return EXCEPTION_EXECUTE_HANDLER;

	case STATUS_ACCESS_VIOLATION:
		CopyExceptionInfo( pExInfo );
		m_primitiveFailureCode = _PrimitiveFailureCode::AccessViolation;
		return EXCEPTION_EXECUTE_HANDLER;

	case static_cast<DWORD>( VmExceptions::CrtFault ):
		CopyExceptionInfo( pExInfo );
		m_primitiveFailureCode = _PrimitiveFailureCode::CrtFault;
		return EXCEPTION_EXECUTE_HANDLER;
	}

	return EXCEPTION_CONTINUE_SEARCH;
}

void OverlappedCall::CopyExceptionInfo( const LPEXCEPTION_POINTERS& pExInfo )
{
	if( m_pExInfo == nullptr )
		m_pExInfo = new ExceptionInfo();
	m_pExInfo->Copy( pExInfo );
}

void OverlappedCall::PerformCall()
{
	// Must only be called from the overlapped thread
	assert( ::GetCurrentThreadId() == m_dwThreadId );

	// Run a call - this will finish by calling SignalCompletion, which will return to it
	// and it (after placing the return value on the stack) then returns here.
	__try {
		Oop* sp = ExternalCalls::CallOverlapped( m_pMethod, static_cast<argcount_t>( m_nArgCount ), this, &m_interpContext );
		if( !IsIntegerObject( sp ) ) {
			// Successful call

#ifdef _DEBUG
			{
				tracelock lock( ThreadTrace() );
				ThreadTrace() << std::hex << GetCurrentThreadId() << L": Completed " << *m_pMethod << "; " << *this << std::endl;
			}
#endif

			Registers& regs = Interpreter::GetRegisters();
			regs.m_stackPointer = sp;
			regs.StoreSpInFrame();
		} else {
			// The call failed as if it were a primitive failure - the args have
			// not been popped and we need to activate the backup smalltalk code.
			// However, since the calling Process is in a wait state, we need to
			// notify the main thread to wake it up
			m_primitiveFailureCode = static_cast<_PrimitiveFailureCode>( Primitive::FailureCode( sp ) );

			// We have to simulate return of the call even though we never made it in order that the main thread transitions through the states to take back control
			ReturnFromFailedCall();
		}
	} __except( CallExceptionFilter( GetExceptionInformation() ) ) {
		// The call was made, but a UHE occurred in it.
		ReturnFromFailedCall();
	}

	assert( m_oteProcess->m_location->GetOverlappedCall() == this );

	// Transition from Completing back to Ready
	ExchangeState( States::Ready, States::Completing );

	// We don't use any of the old context after here, so even if this thread is immediately
	// reused before it gets a chance quiesce, it wont matter
	VERIFY( ::SetEvent( m_hEvtCompleted ) );
}

void OverlappedCall::ReturnFromFailedCall()
{
#ifdef _DEBUG
	{
		tracelock lock( ThreadTrace() );
		ThreadTrace() << std::hex << GetCurrentThreadId() << L": Call failed: " << static_cast<uint32_t>( m_primitiveFailureCode ) << L": " << *this << std::endl;
	}
#endif

	if( ExchangeState( States::Returned, States::Calling ) == States::Calling ) {
		// Failed before the call was attempted, e.g. due to invalid arguments, so we must notify the Interpreter
		// accordingly to wake the calling thread
		NotifyInterpreterOfCallReturn();
		WaitForInterpreter();
	}
}

_PrimitiveFailureCode OverlappedCall::Initiate( CompiledMethod* pMethod, argcount_t argCount )
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

#ifdef _DEBUG
	{
		tracelock lock( ThreadTrace() );
		ThreadTrace() << std::hex << GetCurrentThreadId() << L": Initiate; " << *this << std::endl;
	}
#endif

	// Spin until the call thread is Ready
	States state;
	do {
		state = ExchangeState( States::Pending, States::Ready );
	} while( state == States::Starting );

	// If the thread did not transition from Ready to Pending, e.g. because a nested overlapped call
	// has been made, we can't continue
	switch( state ) {
	case States::Starting:
	case States::Pending:
		// Cannot happen - the loop should not have exited without transitioning Starting->Ready->Pending
		return _PrimitiveFailureCode::AssertionFailure;

	case States::Ready:
		// The call thread was ready, and must how have successfully transitioned from to Pending, so we can proceed
		break;

	case States::Calling:
	case States::Completing:
	case States::Returned:
		// Currently in a call; nested calls are not supported
		return _PrimitiveFailureCode::NotSupported;

	case States::Terminated:
	case States::Unwinding:
		return _PrimitiveFailureCode::IllegalStateChange;

	default:
		// Invalid state
		return _PrimitiveFailureCode::InternalError;
	}

	// Now save down contextual information
	m_pMethod = pMethod;
	m_nArgCount = argCount;
	ASSERT( m_oteProcess == Interpreter::ActualActiveProcessPointer() );

	// Copy context from Interpreter
	// ?? Not sure we'll need all this
	m_interpContext = Interpreter::GetRegisters();

	// As we are about to suspend the process, we must also store down the active frame into
	// the suspended frame, and update the active frame with the current IP/SP.
	m_interpContext.PrepareToSuspendProcess();

	Process* proc = m_oteProcess->m_location;

	// Block the process on its own private Semaphore - this simplifies the completion
	// handling since all that is needed is to async signal the Semaphore from the
	// background thread, and then let the process activation code (in InterpreterProcess.cpp)
	// spot that an overlapped call completion is pending. However it does create
	// a ref. count issue since the Semaphore may be the only ref. to the process, and
	// the process is probably the only ref. to the Semaphore.
	ProcessScheduler::QueueProcessOn( m_oteProcess, reinterpret_cast<LinkedListOte*>( proc->OverlapSemaphore() ) );

	// OK to start the async. operation now
	::SetEvent( m_hEvtGo );

	// TODO: Try a deliberate SwitchToThread here to see effect of call completing before we reschedule

	// Reschedule as we probably need another process to run
	if( ProcessScheduler::Schedule() == m_oteProcess )
		DebugBreak();

	// Interpreter::CheckReferences();
	return _PrimitiveFailureCode::NoError;
}

///////////////////////////////////////////////////////////////////////////////
// Thread management to be used from main interpreter thread

bool OverlappedCall::CanComplete()
{
	// Only Process safe if called from main thread
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	Registers& activeContext = Interpreter::GetRegisters();
	assert( m_interpContext.m_pActiveProcess == activeContext.m_pActiveProcess );

	// If the process has been interrupted, there may be some additional stack frames on top, so we can't complete until the interrupt has returned
	if( m_interpContext.m_pActiveFrame != activeContext.m_pActiveFrame )
		return false;

	if( ExchangeState( States::Completing, States::Returned ) != States::Returned )
		return false;

	assert( m_interpContext.m_stackPointer == activeContext.m_stackPointer );
	return true;
}

void OverlappedCall::OnActivateProcess()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	if( CanComplete() ) {
		// Let the overlapped thread continue
		::SetEvent( m_hEvtGo );

		// And wait for it to finish (non-alertable since we don't want other completions to interfere)
		DWORD dwRet = ::WaitForSingleObject( m_hEvtCompleted, INFINITE );
		if( dwRet != WAIT_OBJECT_0 )
			TraceFormatted( L"%#x: OverlappedCall(%#x) completion wait terminated abnormally with %#x\n", GetCurrentThreadId(), this, dwRet );

		if( m_primitiveFailureCode != _PrimitiveFailureCode::NoError ) {
#ifdef _DEBUG
			{
				tracelock lock( ThreadTrace() );
				ThreadTrace() << std::hex << GetCurrentThreadId() << L": OnActivateProcess(): Call failed " << *this << std::endl;
			}
#endif

			CallFailed();

			m_primitiveFailureCode = _PrimitiveFailureCode::NoError;
		}

		m_interpContext.m_oopNewMethod = reinterpret_cast<MethodOte*>( Pointers.Nil.get() );
	} else {
#ifdef _DEBUG
		if( m_state != States::Ready ) {
			tracelock lock( ThreadTrace() );
			ThreadTrace() << std::hex << GetCurrentThreadId() << L": OnActivateProcess() state = " << static_cast<std::underlying_type<States>::type>( this->m_state ) << std::endl;
		}
#endif
	}
}

void OverlappedCall::SendExceptionInterrupt( VmInterrupt oopInterrupt )
{
	Interpreter::SendVmInterrupt( oopInterrupt, ToOop( ByteArray::NewWithRef( sizeof( EXCEPTION_RECORD ), m_pExInfo->ExceptionRecord ) ) );
}

void OverlappedCall::CallFailed()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );
	assert( Interpreter::m_registers.m_oteActiveProcess == m_oteProcess );

	ASSERT( m_interpContext.m_stackPointer == Interpreter::m_registers.m_stackPointer );
	ASSERT( m_interpContext.m_basePointer == Interpreter::m_registers.m_basePointer );
	Interpreter::m_registers.m_oopNewMethod = m_interpContext.m_oopNewMethod;
	Interpreter::ActivatePrimitiveMethod( m_interpContext.m_oopNewMethod->m_location, m_primitiveFailureCode );

	switch( m_primitiveFailureCode ) {
	case _PrimitiveFailureCode::AccessViolation:
		SendExceptionInterrupt( VmInterrupt::AccessViolation );
		break;
	case _PrimitiveFailureCode::CrtFault:
		SendExceptionInterrupt( VmInterrupt::CrtFault );
		break;
	case _PrimitiveFailureCode::FloatStackCheck:
		SendExceptionInterrupt( VmInterrupt::FpStack );
		break;

	case _PrimitiveFailureCode::FloatDenormalOperand:
	case _PrimitiveFailureCode::FloatDivideByZero:
	case _PrimitiveFailureCode::FloatInexactReult:
	case _PrimitiveFailureCode::FloatInvalidOperation:
	case _PrimitiveFailureCode::FloatOverflow:
	case _PrimitiveFailureCode::FloatUnderflow:
	case _PrimitiveFailureCode::FloatMultipleFaults:
	case _PrimitiveFailureCode::FloatMultipleTraps:
		Interpreter::SendVmInterrupt( VmInterrupt::FpFault, ToOop( ByteArray::NewWithRef( sizeof( _FPIEEE_RECORD ), m_pIeeeFpRecord ) ) );
		break;

	case _PrimitiveFailureCode::IntegerOverflow:
	case _PrimitiveFailureCode::PrivilegedInstruction:
	case _PrimitiveFailureCode::IllegalInstruction:
		SendExceptionInterrupt( VmInterrupt::Exception );
		break;
	case _PrimitiveFailureCode::IntegerDivideByZero:
		Interpreter::SendZeroDivideInterrupt( m_pExInfo );
		break;
	case _PrimitiveFailureCode::NoMemory:
		Interpreter::OutOfMemory( m_pExInfo );
		break;

	case _PrimitiveFailureCode::StackOverflow:
		// We don't translate this to the StackOverflow interrupt, as this is a native stack overflow, not Smalltalk stack
		SendExceptionInterrupt( VmInterrupt::Exception );
		break;

	default:
		// Handle as normal primitive failure
		break;
	}
}

int OverlappedCall::IeeeFpHandler( _FPIEEE_RECORD* pIeeeFpException )
{
	OverlappedCall* pThis = m_pThis;
	if( pThis->m_pIeeeFpRecord == nullptr )
		pThis->m_pIeeeFpRecord = (_FPIEEE_RECORD*) _aligned_malloc_dbg( sizeof( _FPIEEE_RECORD ), 16, __FILE__, __LINE__ );
	memcpy( pThis->m_pIeeeFpRecord, pIeeeFpException, sizeof( _FPIEEE_RECORD ) );
	return EXCEPTION_EXECUTE_HANDLER;
}

namespace {
// An exception for another thread to raise
struct ThreadException {
	DWORD code;
	DWORD flags;
	DWORD argumentCount;
	ULONG_PTR arguments[ EXCEPTION_MAXIMUM_PARAMETERS ];
};

// The APC that raises the exception in the thread it runs in. It deletes the
// heap copy first: the exception unwinds through the thread's code without
// running C++ destructors.
void NTAPI RaiseThreadExceptionApc( ULONG_PTR param )
{
	ThreadException* queued = reinterpret_cast<ThreadException*>( param );
	const ThreadException exception = *queued;
	delete queued;
	::RaiseException( exception.code, exception.flags, exception.argumentCount, exception.arguments );
}

// Raise an exception in another thread the next time it enters an alertable
// wait (such as WaitForSingleObjectEx), by queueing an APC to it
void RaiseThreadException( HANDLE hThread, DWORD code, DWORD flags, std::span<const ULONG_PTR> arguments )
{
	assert( arguments.size() <= EXCEPTION_MAXIMUM_PARAMETERS );
	auto exception = std::make_unique<ThreadException>();
	exception->code = code;
	exception->flags = flags;
	exception->argumentCount = static_cast<DWORD>( arguments.size() );
	std::copy( arguments.begin(), arguments.end(), exception->arguments );
	if( ::QueueUserAPC( RaiseThreadExceptionApc, hThread, reinterpret_cast<ULONG_PTR>( exception.get() ) ) ) {
		// The APC owns it now
		exception.release();
	}
}
} // namespace

// Fire off an exception from the main thread into the overlapped thread to cause it
// to terminate the next time it enters an alertable wait state. This may not happen
// immediately.
bool OverlappedCall::QueueTerminate()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	// Although there is a race condition here, in that the thread may terminate after this
	// test, we don't care because the thread handle will be nulled, and the operations against
	// a NULL thread handle are benign.
	States previousState = ExchangeState( States::Terminated );
	if( previousState == States::Terminated || m_hThread == nullptr )
		// Already terminated/terminating
		return false;

	// If the thread has entered its base try/catch block then we must use an exception
	// to terminate it. If it hasn't then when it does it will not be able to transition to
	// the running state, and will recognise that as a termination request and drop out.
	if( previousState != States::Starting ) {
#ifdef _DEBUG
		{
			tracelock lock( ThreadTrace() );
			ThreadTrace() << std::hex << GetCurrentThreadId() << L": Queue terminate; " << *this << std::endl;
		}
#endif

		// Terminate the thread by queueing an APC to it which will raise the terminate exception
		// This will be trapped in the entry point routine, which is static and will not access
		// any of the state herein
		const ULONG_PTR args[] = { reinterpret_cast<ULONG_PTR>( this ) };
		RaiseThreadException( m_hThread, static_cast<DWORD>( VmExceptions::TerminateThread ), EXCEPTION_NONCONTINUABLE, args );
	}

	// Ensure running and therefore able to receive termination request
	while( long( ::ResumeThread( m_hThread ) ) > 0 )
		continue;

	return true;
}

///////////////////////////////////////////////////////////////////////////////
// Thread main function

int OverlappedCall::MainExceptionFilter( DWORD exceptionCode )
{
	switch( static_cast<VmExceptions>( exceptionCode ) ) {
	case VmExceptions::CrtFault:
		// CRT faults occurring in the function called on the thread should have been trapped by the call filter
		return EXCEPTION_CONTINUE_EXECUTION;

	case VmExceptions::TerminateThread:
		return EXCEPTION_EXECUTE_HANDLER;
	}

	return EXCEPTION_CONTINUE_SEARCH;
}

static void InvalidCrtParameterHandler(
	wchar_t const* expression,
	wchar_t const* function,
	wchar_t const* file,
	unsigned int line,
	uintptr_t pReservered )
{
	TRACE( L"%x: CRT parameter fault in '%s' of %s, %s(%u)", GetCurrentThreadId(), expression, function, file, line );
	ULONG_PTR args[ 1 ];
	args[ 0 ] = errno;
	::RaiseException( static_cast<DWORD>( VmExceptions::CrtFault ), 0, 1, (CONST ULONG_PTR*) args );
}

int OverlappedCall::TryMain()
{
	m_pThis = this;
	int ret;
	__try {
		_set_thread_local_invalid_parameter_handler( InvalidCrtParameterHandler );
		// Pick up the FP control word settings from the owning process
		m_oteProcess->m_location->ResetFp();
		ret = Main();
	} __except( MainExceptionFilter( GetExceptionCode() ) ) {
#ifdef _DEBUG
		{
			tracelock lock( ThreadTrace() );
			ThreadTrace() << std::hex << GetCurrentThreadId() << L": Terminating; " << *this << std::endl;
		}
#endif

		ret = 0;
	}

	NotifyInterpreterOfTermination();

	Term(); // Thread is terminating, so don't want handles (also lets Complete() know we have terminated)

	return ret;
}

// Static entry point required by _beginthreadex()
unsigned OverlappedCall::ThreadMain( void* pvClosure )
{
	assert( ::GetCurrentThreadId() != Interpreter::MainThreadId() );

	// Take over the initial reference (while thread is running,
	// this keeps a reference on the OverlappedCall object which will then
	// be released when the smart pointer goes out of scope at the end of
	// this function, at which point the call will normally be deleted,
	// unless that is something else is holding a reference to it.)
	OverlappedCallPtr pThis( static_cast<OverlappedCall*>( pvClosure ), adoptRef );

	// N.B. OC may not actually deleted as may still be ref'd from APC queue, etc
	return pThis->TryMain();
}

int OverlappedCall::Main()
{
	int ret;

	// The main thread should spin waiting for us to become Ready, then it will normally change the state to Pending
	// and allow the call request to proceed.
	if( ExchangeState( States::Ready, States::Starting ) == States::Starting )
		ret = ProcessRequests();
	else {
		// Terminated even before ready for first request
		ret = -1;
	}

	return ret;
}

// Queue an APC to let the main thread know that the overlapped thread has terminated
// this allows it to update its pending terminations list
bool OverlappedCall::NotifyInterpreterOfTermination()
{
	assert( ::GetCurrentThreadId() == m_dwThreadId );
	return QueueForInterpreter( TerminatedApc );
}

// APC fired off to main thread when an overlapped thread has actually terminated as requested,
// i.e. the overlapped call thread is no longer running (or as good as dead)
void OverlappedCall::TerminatedApc( ULONG_PTR param )
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	// Message queued from overlapped thread to main thread
	OverlappedCallPtr pThis = BeginMainThreadApc( param );

#ifdef _DEBUG
	{
		tracelock lock( pThis->ThreadTrace() );
		pThis->ThreadTrace() << std::hex << GetCurrentThreadId() << L": TerminatedApc; " << *pThis << std::endl;
	}
#endif

	// Remove associated Process from the interpreters list and reschedule it
	pThis->RemoveFromPendingTerminations();
}

// The receiver has terminated. Remove from the Processor's Pending Terminations
// list. Answer whether the process was actually on that list.
void OverlappedCall::RemoveFromPendingTerminations()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	ProcessOte* oteProc = PendingTerms()->Remove( m_oteProcess );
	if( oteProc == m_oteProcess ) {
		Process* myProc = oteProc->m_location;
		assert( myProc->GetOverlappedCall() == this );
		myProc->ClearOverlappedCall();

		// Return it to the scheduling queues - we resume it to cause a scheduling decision to be made.
		ProcessScheduler::Resume( oteProc );
		// Remove the reference that was from the pending terminations list
		oteProc->CountDown();
	} else {
		assert( oteProc->IsNil() );
	}

	NilOutPointer( m_oteProcess );

	// Remove the call from the active calls. That may release the last
	// reference, deleting this call, so it is done last: the reference is moved
	// out of the vector first, and released at the end of the block.
	auto it = std::ranges::find( s_activeCalls, this, &OverlappedCallPtr::get );
	if( it != s_activeCalls.end() ) {
		OverlappedCallPtr call = std::move( *it );
		s_activeCalls.erase( it );
	}
}

// Let the interpreter know that this thread has completed the call, and is ready to finish
// up the external call (clear arguments off the stack of the calling process and push
// on the return value). We have to do this in synchronisation with the main thread since it
// may involve memory management activities, etc, therefore we signal the Semaphore
// on which the process is waiting, and when the main thread processes this signal it
// will realise that a completion is waiting and send back an appropriate notification
// and then itself wait for the completion to take place on this thread.
void OverlappedCall::NotifyInterpreterOfCallReturn()
{
	// Must only be called from the overlapped thread
	assert( ::GetCurrentThreadId() == m_dwThreadId );

#ifdef _DEBUG
	{
		tracelock lock( ThreadTrace() );
		ThreadTrace() << std::hex << GetCurrentThreadId() << L": NotifyInterpreterOfCallReturn(), failure code = " << (SmallInteger) m_primitiveFailureCode << std::endl;
	}
#endif

	ExchangeState( States::Returned, States::Calling );
	Process* myProc = GetProcess();
	VirtualMachine::Current().Events().Signal( myProc->OverlapSemaphore() );

	// We must set this event in case the main thread has quiesced
	VirtualMachine::Current().Events().SetWakeupEvent();
}

void OverlappedCall::WaitForInterpreter()
{
	// Must only be called from the overlapped thread
	assert( ::GetCurrentThreadId() == m_dwThreadId );

	// Wait for main thread to process the async signal and permit us to continue
	DWORD dwRet;
	while( ( dwRet = ::WaitForSingleObjectEx( m_hEvtGo, 5000, TRUE ) ) != WAIT_OBJECT_0 ) {
		ThreadTrace() << std::hex << GetCurrentThreadId() << L": WaitForInterpreter, wait interrupted (" << dwRet << "); " << *this << std::endl;
		if( dwRet == WAIT_ABANDONED ) {
			// Event deleted, etc, so terminate the thread
			::RaiseException( static_cast<DWORD>( VmExceptions::TerminateThread ), EXCEPTION_NONCONTINUABLE, 0, NULL );
		}

		// Interrupted to process an APC (probably a termination request) or due to a timeout
		assert( dwRet == WAIT_IO_COMPLETION || dwRet == WAIT_TIMEOUT );
	}
}

///////////////////////////////////////////////////////////////////////////////
// The call on the worker thread has returned to the call primitive.
// We can't complete the call until the main thread is ready to accept it, so
// we must notify it that there is a call pending completion, and wait for it
// to reactivate the blocked process associated with this overlapped call.
//
void OverlappedCall::OnCallReturned()
{
	// Must always be called from the worker thread
	assert( ::GetCurrentThreadId() == m_dwThreadId );

	NotifyInterpreterOfCallReturn();

#ifdef _DEBUG
	{
		tracelock lock( ThreadTrace() );
		ThreadTrace() << std::hex << GetCurrentThreadId() << L": OnCallReturned, waiting to complete; " << *this << std::endl;
	}
#endif

	// if (inPrim) DebugBreak();

	WaitForInterpreter();

	if( GetProcess()->GetOverlappedCall() != this || m_state != States::Completing ) {
		assert( FALSE );
		CrashDump::Request( L"Terminated overlapped call got though to completion (%#x)\nPlease contact Object Arts.", GetProcess()->GetOverlappedCall() );
		RaiseException( static_cast<DWORD>( VmExceptions::TerminateThread ), EXCEPTION_NONCONTINUABLE, 0, NULL );
	}

	// We should now be running to the exclusion of the interpreter main thread, and no other
	// threads should be accessing any of the interpreter or object memory state

#ifdef _DEBUG
	{
		tracelock lock( ThreadTrace() );
		ThreadTrace() << std::hex << GetCurrentThreadId() << L": OnCallReturned, completing; " << *this << std::endl;
	}
#endif

	// OK, now ready to pop args and push result on stack (in sync with main thread)
	const Registers& activeContext = Interpreter::GetRegisters();
	// The process must be the active one in order to complete
	assert( m_interpContext.m_pActiveProcess == activeContext.m_pActiveProcess );

	if( m_interpContext.m_stackPointer != activeContext.m_stackPointer ) {
		CrashDump::Request( L"Overlapped call stack modified before could complete!" );
		DEBUG_BREAK();
	}

	// Our event will be signalled again when we return to the
}

///////////////////////////////////////////////////////////////////////////////
// Interpreter primitive helpers

void OverlappedCall::MarkRoots()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	for( const OverlappedCallPtr& call : s_activeCalls )
		GarbageCollector::MarkRoot( reinterpret_cast<Ote*>( call->m_oteProcess ) );
}

#ifdef _DEBUG
void OverlappedCall::ReincrementProcessReferences()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	for( const OverlappedCallPtr& call : s_activeCalls )
		call->m_oteProcess->CountUp();
}
#endif
