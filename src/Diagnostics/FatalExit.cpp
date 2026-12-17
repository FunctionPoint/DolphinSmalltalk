// FatalExit.cpp: ending the VM after an error it can't recover from
// (FatalExit.h)

#include "pch.h"
#include "Ist.h"

#include "RcVm.h"
#include "VmException.h"
#include "ErrorReport.h"
#include "FatalExit.h"
#include "CrashDump.h"

// The longest message, in characters, that the functions here format
constexpr size_t MessageBufferSize = 1024;

void FatalExit::RaiseArray( int code, size_t count, const ULONG_PTR* args )
{
	::RaiseException(
		MAKE_CUST_SCODE( SEVERITY_ERROR, FACILITY_NULL, code ),
		EXCEPTION_NONCONTINUABLE,
		static_cast<DWORD>( count ),
		args );
	// A noncontinuable exception can't return here
	__assume( false );
}

void FatalExit::Exit( int exitCode )
{
	Raise( IDP_EXIT, exitCode );
}

void FatalExit::ReportException( const EXCEPTION_RECORD& exRec )
{
	// The low bits of the VM's exception codes are the message's resource ID
	// (see Raise and VmException.h)
	int promptId = exRec.ExceptionCode & 0x2FF;

	std::wstring message = ErrorReport::FormatArray( promptId, exRec.ExceptionInformation );
	End( message.c_str() );
}

void FatalExit::ReportSystemException( EXCEPTION_POINTERS* exInfo )
{
	CrashDump::Write( exInfo, nullptr );

	// The system's message for the exception, from ntdll's message table,
	// followed by where the crash dump went
	wchar_t buffer[ MessageBufferSize ] = L"";
	DWORD statusCode = exInfo->ExceptionRecord->ExceptionCode;
	DWORD length = ::FormatMessageW(
		FORMAT_MESSAGE_FROM_HMODULE | FORMAT_MESSAGE_ARGUMENT_ARRAY,
		::GetModuleHandleW( L"ntdll" ),
		statusCode,
		0,
		buffer,
		MessageBufferSize,
		reinterpret_cast<va_list*>( exInfo->ExceptionRecord->ExceptionInformation ) );

	std::wstring appTitle = ErrorReport::AppTitle();
	ULONG_PTR args[ 2 ] = { reinterpret_cast<ULONG_PTR>( appTitle.c_str() ), reinterpret_cast<ULONG_PTR>( CrashDump::LogPath().c_str() ) };
	std::wstring message = std::wstring( buffer, length ) + L"\r\n" + ErrorReport::FormatArray( IDP_CRASH_DUMPED, args );

	End( message.c_str() );
}

void FatalExit::End( const wchar_t* msg )
{
	::FatalAppExitW( 0, msg );
	// FatalAppExitW ends the process
	__assume( false );
}
