// FaultHandler.cpp: what the VM does with the faults and exceptions that reach it while it runs (FaultHandler.h)

#include "pch.h"
#include "Ist.h"

#include "VmException.h"
#include "VirtualMachine.h"
#include "FaultHandler.h"
#include "CrashDump.h"
#include "ObjectPrinter.h"

FaultHandler::FaultHandler( const VirtualMachine& vm ) :
	m_vm( vm )
{
}

int FaultHandler::IgnoreUnwindsFilter( EXCEPTION_POINTERS* pExceptionInfo ) const
{
	EXCEPTION_RECORD* pExRec = pExceptionInfo->ExceptionRecord;
	DWORD exceptionCode = pExRec->ExceptionCode;

	switch( (VmExceptions) exceptionCode ) {
	case VmExceptions::CallbackUnwind:
	case VmExceptions::CallbackExit: {
		tracelock lock( Trace() );
		Trace() << L"Warning: Ignoring extraneous unwind " << std::hex << reinterpret_cast<PVOID>( static_cast<uintptr_t>( exceptionCode ) ) << std::endl;
	}
		return EXCEPTION_CONTINUE_EXECUTION;

	case VmExceptions::DumpStatus:
		CrashDump::Write( pExceptionInfo, m_vm.ImagePath().c_str() );
		return EXCEPTION_CONTINUE_EXECUTION;

	case VmExceptions::Exit:
	default:
		break;
	}

	return EXCEPTION_CONTINUE_SEARCH;
}

LONG WINAPI FaultHandler::TopLevelExceptionFilter( EXCEPTION_POINTERS* pExceptionInfo )
{
	{
		tracelock lock( Trace() );
		Trace()
			<< L"ERROR: An unhandled exception occurred in thread " << GetCurrentThreadId()
			<< L", see Dolphin Crash Dump (if configured)" << std::endl;
	}
	VirtualMachine* vm = VirtualMachine::Instance();
	CrashDump::Write( pExceptionInfo, vm != nullptr ? vm->ImagePath().c_str() : nullptr );

	LPTOP_LEVEL_EXCEPTION_FILTER previous = vm != nullptr ? vm->Faults().m_previousTopFilter : nullptr;
	return previous ? previous( pExceptionInfo ) : EXCEPTION_CONTINUE_SEARCH;
}

int FaultHandler::RunFilter( EXCEPTION_POINTERS* pExceptionInfo, EXCEPTION_RECORD& exRec ) const
{
	exRec = *pExceptionInfo->ExceptionRecord;
	int action;
	DWORD code = pExceptionInfo->ExceptionRecord->ExceptionCode;

	if( code >= seVmFirst && code <= seVmLast ) {
		action = EXCEPTION_EXECUTE_HANDLER;
		if( code != static_cast<DWORD>( VmExceptions::Exit ) )
			CrashDump::Write( pExceptionInfo, m_vm.ImagePath().c_str() );
	} else
		action = EXCEPTION_CONTINUE_SEARCH;

	return action;
}

void FaultHandler::InvalidParameterHandler(
	wchar_t const* expression,
	wchar_t const* function,
	wchar_t const* file,
	unsigned int line,
	uintptr_t pReserved )
{
	TRACE( L"CRT parameter fault in '%s' of %s, %s(%u)", expression, function, file, line );
	ULONG_PTR args[ 1 ];
	args[ 0 ] = errno;
	::RaiseException( static_cast<DWORD>( VmExceptions::CrtFault ), 0, 1, (CONST ULONG_PTR*) args );
}

void FaultHandler::Restore()
{
	SetUnhandledExceptionFilter( m_previousTopFilter );
	m_previousTopFilter = nullptr;
	_set_invalid_parameter_handler( m_previousInvalidParameterHandler );
#ifdef _DEBUG
	_CrtSetReportMode( _CRT_ASSERT, m_previousCrtAssertMode );
#endif
}

void FaultHandler::Install()
{
	m_previousTopFilter = SetUnhandledExceptionFilter( TopLevelExceptionFilter );
	m_previousInvalidParameterHandler = _set_invalid_parameter_handler( InvalidParameterHandler );
#ifdef _DEBUG
	// The debug CRT validates parameters with an assertion before calling the invalid parameter handler above, and
	// by default shows that assertion in a modal "Debug Assertion Failed" dialog. That blocks the image whenever it
	// deliberately passes a bad argument to a CRT function to test the VM's CRT fault handling (e.g. VMTest calls
	// _close(-1)), and hangs headless runs. Send CRT assertions to the debugger output instead, so the call carries
	// on to InvalidParameterHandler and the image gets its CRTError, as with the release CRT.
	// They still go to stderr as well, if RedirectAssertions sent them there.
	m_previousCrtAssertMode = _CrtSetReportMode( _CRT_ASSERT, _CRTDBG_MODE_DEBUG );
	if( m_previousCrtAssertMode & _CRTDBG_MODE_FILE )
		_CrtSetReportMode( _CRT_ASSERT, _CRTDBG_MODE_DEBUG | _CRTDBG_MODE_FILE );
#endif
}

#ifdef _DEBUG
void FaultHandler::RedirectAssertions()
{
	wchar_t value[ 2 ];
	const DWORD length = ::GetEnvironmentVariableW( L"DOLPHIN_ASSERT_TO_STDERR", value, static_cast<DWORD>( std::size( value ) ) );
	if( length == 0 || ( length == 1 && value[ 0 ] == L'0' ) )
		return;

	// assert, which ends the process through abort: without its own message or
	// Windows Error Reporting, that is just an exit with code 3
	_set_error_mode( _OUT_TO_STDERR );
	_set_abort_behavior( 0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT );

	// ASSERT and _ASSERTE, and the CRT's own assertions
	_CrtSetReportMode( _CRT_ASSERT, _CRTDBG_MODE_DEBUG | _CRTDBG_MODE_FILE );
	_CrtSetReportFile( _CRT_ASSERT, _CRTDBG_FILE_STDERR );
}
#endif
