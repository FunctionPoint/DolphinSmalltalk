#pragma once

/******************************************************************************

	File: OverlappedCall.h

	Description:

	Overlapped external calls, each run on a thread of its own.

******************************************************************************/

#include "Ist.h"
#include "Interpreter.h"
#include "IntrusivePtr.h"

#include <atomic>
#include <vector>

class OverlappedCall;
using OverlappedCallPtr = IntrusivePtr<OverlappedCall>;
class ExceptionInfo;

class OverlappedCall
{
public:
	// Allocate/free methods for maintaining pool of available blocks
	bool QueueTerminate();

	friend std::wostream& operator<<( std::wostream& stream, const OverlappedCall& oc );
	friend class ExternalCalls; // ExternalCalls::Call calls OnCallReturned

	uint32_t AddRef();
	uint32_t Release();

	enum class States {
		Terminated,
		Unwinding,
		Starting,
		Ready,
		Pending,
		Calling,
		Returned,
		Completing
	};

	States BeUnwinding();
	States BeUnwound();
	// This is only a point in time indication - not thread safe
	bool IsInCall() const
	{
		return m_state >= States::Pending;
	}

private:
	///////////////////////////////////////////////////////////////////////////
	// Private member functions

	OverlappedCall( ProcessOte* );
	~OverlappedCall();

	St::Process* GetProcess()
	{
		assert( (Ote*) m_oteProcess != Pointers.Nil );
		return m_oteProcess->m_location;
	}

	// Start corresponding OS thread
	bool BeginThread();

	void Init();
	void Term();
	void Free();

	void TerminateThread();

	DWORD WaitForRequest();
	int ProcessRequests();
	void PerformCall();
	void ReturnFromFailedCall();
	int CallExceptionFilter( LPEXCEPTION_POINTERS pExInfo );
	void CopyExceptionInfo( const LPEXCEPTION_POINTERS& pExInfo );
	OverlappedCall::States ExchangeState( States exchange );
	OverlappedCall::States ExchangeState( States exchange, States comperand );

	int Main();
	int TryMain();

	// Called by ExternalCalls::Call when the external function returns
	void OnCallReturned();
	bool CanComplete();
	void NotifyInterpreterOfCallReturn();

	// Queue a notification to the interpreter thread that an overlapped thread
	// has received a termination signal
	bool NotifyInterpreterOfTermination();
	void WaitForInterpreter();

	void RemoveFromPendingTerminations();

	bool QueueForInterpreter( PAPCFUNC pfnApc );
	bool QueueForMe( PAPCFUNC pfnApc );

public:
	///////////////////////////////////////////////////////////////////////////
	// Static member functions

	static void Initialize();
	static void Uninitialize();

	static OverlappedCallPtr GetActiveProcessOverlappedCall();
	_PrimitiveFailureCode Initiate( St::CompiledMethod* pMethod, argcount_t nArgCount );

	static St::Semaphore* PendingTerms();

	static void MarkRoots();
	static void OnCompact();

	void OnActivateProcess();

	void SendExceptionInterrupt( VmInterrupt oopInterrupt );

	void CallFailed();

	static int IeeeFpHandler( _FPIEEE_RECORD* pIeeeFpException );

#ifdef _DEBUG
	static void ReincrementProcessReferences();
#endif

private:
	// Low-level management routines
	static OverlappedCallPtr New( ProcessOte* );

	// Thread entry point function
	static unsigned ThreadMain( void* pThis );
	static int MainExceptionFilter( DWORD exceptionCode );

	// APC functions (APCs are used to queue messages between threads)
	static void TerminatedApc( ULONG_PTR param );
	static OverlappedCallPtr BeginApc( ULONG_PTR param );
	static OverlappedCallPtr BeginMainThreadApc( ULONG_PTR param );

	void Compact();

	///////////////////////////////////////////////////////////////////////////
	// Static data members
private:
	// Every call with a thread, each holding a reference; only the interpreter's
	// thread uses it
	static std::vector<OverlappedCallPtr> s_activeCalls;

	static bool s_bShutdown;

	///////////////////////////////////////////////////////////////////////////
	// Data members
public:
#ifdef _DEBUG
	// Each call's thread traces to a stream of its own, so it never contends with the interpreter's (unlocked) writes
	tracestream m_trace;
#endif

	// The stream this call traces to: its own in Debug, the VM's log (Trace()) in Release
	tracestream& ThreadTrace()
	{
#ifdef _DEBUG
		return m_trace;
#else
		return Trace();
#endif
	}

	// Context of the process for which we are running
	Registers m_interpContext;
	ProcessOte* m_oteProcess; // paired Smalltalk Process
	std::atomic<uint32_t> m_nRefs;

	HANDLE m_hThread;		// thread handle (returned by _beginthread(ex))
	DWORD m_dwThreadId;		// thread's ID
	HANDLE m_hEvtGo;		// Set when ready to initiate a call (auto-reset)
	HANDLE m_hEvtCompleted; // Set when call has completed (auto-reset)

	// Method causing this overlapped call to start executing
	St::CompiledMethod* m_pMethod;
	argcount_t m_nArgCount;

private:
	volatile States m_state;
	_PrimitiveFailureCode m_primitiveFailureCode;
	ExceptionInfo* m_pExInfo;
	_FPIEEE_RECORD* m_pIeeeFpRecord;

	// We have to use thread local storage to be able to pass in a 'this' pointer to our IEEE FP fault handler because _fpieee_flt doesn't accept a closure parameter and will only call a static function
	thread_local static OverlappedCall* m_pThis;
};

std::wostream& operator<<( std::wostream& stream, const OverlappedCall& oc );
