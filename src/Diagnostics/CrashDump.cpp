// CrashDump.cpp: the VM's crash and status reports (CrashDump.h)

#include "pch.h"
#include "Ist.h"

#include "Environment.h"
#include "Interpreter.h"
#include "VirtualMachine.h"
#include "Diagnostics.h"
#include "VmException.h"
#include "VirtualMemoryStats.h"
#include "CrashDump.h"
#include "ObjectPrinter.h"

#include <codecvt>

// The depths of a crash report's stack and stack trace
constexpr size_t DefaultStackDepth = 300;
constexpr size_t DefaultWalkbackDepth = CrashDump::AllFrames;

// The most characters of an exception parameter shown as text
constexpr int MaxDumpParmChars = 40;

std::wstring CrashDump::s_logPath;

// Warning about SEH and destructable objects
#pragma warning( disable : 4509 )

namespace {
	// A time and date in the system's formats, for the report headers
	std::wostream& operator<<( std::wostream& stream, const SYSTEMTIME& st )
	{
		wchar_t buf[ 128 ];
		::GetTimeFormatW( LOCALE_SYSTEM_DEFAULT, TIME_FORCE24HOURFORMAT, &st, NULL, buf, 128 );
		stream << buf << L", ";
		::GetDateFormatW( LOCALE_SYSTEM_DEFAULT, DATE_SHORTDATE, &st, NULL, buf, 128 );
		return stream << buf;
	}
}

const std::wstring& CrashDump::LogPath()
{
	return s_logPath;
}

void CrashDump::WriteContext( std::wostream& stream, const CONTEXT& context )
{
	using std::setw;
	std::wostream::char_type fill = stream.fill( '0' );
	stream.setf( std::ios::uppercase );
	stream << std::hex
		   << L"RAX = " << setw( 16 ) << context.Rax << L" RBX = " << setw( 16 ) << context.Rbx << L" RCX = " << setw( 16 ) << context.Rcx << std::endl
		   << L"RDX = " << setw( 16 ) << context.Rdx << L" RSI = " << setw( 16 ) << context.Rsi << L" RDI = " << setw( 16 ) << context.Rdi << std::endl
		   << L"R8  = " << setw( 16 ) << context.R8 << L" R9  = " << setw( 16 ) << context.R9 << L" R10 = " << setw( 16 ) << context.R10 << std::endl
		   << L"R11 = " << setw( 16 ) << context.R11 << L" R12 = " << setw( 16 ) << context.R12 << L" R13 = " << setw( 16 ) << context.R13 << std::endl
		   << L"R14 = " << setw( 16 ) << context.R14 << L" R15 = " << setw( 16 ) << context.R15 << L" RIP = " << setw( 16 ) << context.Rip << std::endl
		   << L"RSP = " << setw( 16 ) << context.Rsp << L" RBP = " << setw( 16 ) << context.Rbp << L" EFL = " << setw( 8 ) << context.EFlags << std::endl
		   << L"CS = " << setw( 4 ) << context.SegCs << L" SS = " << setw( 4 ) << context.SegSs << L" DS = " << setw( 4 ) << context.SegDs << std::endl
		   << L"ES = " << setw( 4 ) << context.SegEs << L" FS = " << setw( 4 ) << context.SegFs << L" GS = " << setw( 4 ) << context.SegGs << std::endl;
	stream.fill( fill );
	stream.unsetf( std::ios::uppercase );
}

void CrashDump::WriteMemoryStats( std::wostream& stream, const VirtualMemoryStats& stats )
{
	stream << std::dec << "System memory committed: " << stats.UsedMb() << "Mb" << std::endl
		   << "System memory available: " << stats.FreeMb() << "Mb" << std::endl;
}

void CrashDump::WriteHeaderLine( std::wostream& stream, const wchar_t* text )
{
	auto len = text == nullptr ? 0u : wcslen( text ) + 2;
	auto prefix = ( 80u - len ) / 2;
	for( auto i = 0u; i < prefix; i++ )
		stream << L'*';
	if( len > 0 )
		stream << L' ' << text << L' ';
	auto suffix = 80u - len - prefix;
	for( auto i = 0u; i < suffix; i++ )
		stream << L'*';
	stream << std::endl;
}

void CrashDump::WriteReport( EXCEPTION_POINTERS* pExceptionInfo, std::wostream& stream, size_t stackDepth, size_t walkbackDepth )
{
	SYSTEMTIME stNow;
	GetLocalTime( &stNow );

	stream << std::endl;
	WriteHeaderLine( stream, nullptr );

	EXCEPTION_RECORD* pExRec = pExceptionInfo->ExceptionRecord;
	DWORD exceptionCode = pExRec->ExceptionCode;

	WriteHeaderLine( stream, L"Dolphin Crash Dump Report" );

	{
		std::wstring vmVersionString = ModuleInfo::VmProductVersion();
		if( vmVersionString.size() > 0 )
			WriteHeaderLine( stream, ( L"VM version: " + vmVersionString ).c_str() );
	}

	// The executable's file name, without its folder
	std::wstring exePath = ModuleInfo::FilePath( GetModuleHandle( NULL ) );
	const wchar_t* szFileName = exePath.c_str() + ( exePath.find_last_of( L"\\/" ) + 1 );
	std::wstring moduleName;

	stream << std::endl
		   << stNow
		   << L": " << szFileName
		   << L" caused an unhandled Win32 Exception "
		   << reinterpret_cast<PVOID>( static_cast<uintptr_t>( exceptionCode ) ) << std::endl
		   << L"at " << pExRec->ExceptionAddress;

	// Determine the module in which it occurred
	MEMORY_BASIC_INFORMATION mbi;
	::VirtualQuery( pExRec->ExceptionAddress, &mbi, sizeof( mbi ) );
	HMODULE hMod = HMODULE( mbi.AllocationBase );

	moduleName = ModuleInfo::FilePath( hMod );
	stream << L" in module " << hMod << L" (" << ( moduleName.empty() ? L"<UNKNOWN>" : moduleName.c_str() ) << L")" << std::endl
		   << std::endl;

	const DWORD NumParms = pExRec->NumberParameters;
	if( NumParms > 0 ) {
		stream << L"*----> Exception Parameters <----*" << std::endl;
		std::wostream::char_type fill = stream.fill( L'0' );
		stream.setf( std::ios::uppercase );
		stream << std::hex;
		for( auto i = 0u; i < NumParms; i++ ) {
			uintptr_t parm = pExRec->ExceptionInformation[ i ];
			stream << std::setw( sizeof( uintptr_t ) << 1 ) << parm << L"	";
			uint8_t* pBytes = reinterpret_cast<uint8_t*>( parm );
			if( !IsBadReadPtr( pBytes, MaxDumpParmChars ) ) {
				wchar_t buf[ MaxDumpParmChars + 1 ];
				wcsncpy_s( buf, reinterpret_cast<LPCWSTR>( pBytes ), MaxDumpParmChars );
				buf[ MaxDumpParmChars ] = 0;
				stream << buf;
			}
			stream << std::endl;
		}
		stream.fill( fill );
		stream.unsetf( std::ios::uppercase );
		stream << std::endl;
	}

	DWORD dwThreadId = GetCurrentThreadId();
	stream << L"*----> CPU Context for thread 0x" << std::hex << dwThreadId
		   << L" <----*" << std::endl;
	WriteContext( stream, *pExceptionInfo->ContextRecord );
	stream << std::endl;

	{
		VirtualMemoryStats memStats;
		stream << L"*----> Memory Statistics <----*" << std::endl;
		WriteMemoryStats( stream, memStats );
		stream << std::endl;
	}

	DWORD dwMainThreadId = Interpreter::MainThreadId();
	if( dwThreadId == dwMainThreadId ) {
		DWORD dwCode = 0;
		_try
		{
			Diagnostics::DumpContext( pExceptionInfo, stream );

			stream << std::endl
				   << L"*----> Stack Back Trace <----*" << std::endl;
			Diagnostics::StackTraceOn( stream, walkbackDepth );

			Diagnostics::DumpStack( stream, stackDepth );
		}
		_except( ( dwCode = GetExceptionCode() ), EXCEPTION_EXECUTE_HANDLER )
		{
			stream << std::endl
				   << L"***Unable to generate complete exception report ("
				   << std::hex << dwCode << L')' << std::endl;
		}
	} else {
		stream << L"****N.B. This exception did NOT occur in the main Dolphin execution thread ****" << std::endl
			   << std::endl;

		stream << L"*----> CPU Context for main thread 0x" << std::hex << dwMainThreadId
			   << L" <----*" << std::endl;

		// An overlapped thread
		HANDLE hMain = Interpreter::MainThreadHandle();
		DWORD dwRet = SuspendThread( hMain );
		if( static_cast<int32_t>( dwRet ) >= 0 ) {
			CONTEXT ctxMain;
			memset( &ctxMain, 0, sizeof( CONTEXT ) );
			ctxMain.ContextFlags = CONTEXT_FULL;
			if( ::GetThreadContext( hMain, &ctxMain ) ) {
				WriteContext( stream, ctxMain );
				stream << std::endl;

				::VirtualQuery( reinterpret_cast<void*>( ctxMain.Rip ), &mbi, sizeof( mbi ) );
				hMod = HMODULE( mbi.AllocationBase );

				moduleName = ModuleInfo::FilePath( hMod );
				stream << L"In module " << hMod << L" (" << ( moduleName.empty() ? L"<UNKNOWN>" : moduleName.c_str() ) << L")" << std::endl
					   << std::endl;
			} else
				stream << std::endl
					   << L"*** Unable to access main interpter thread context ("
					   << std::dec << GetLastError() << L")" << std::endl;

			::ResumeThread( hMain );
		} else {
			stream << std::endl
				   << L"*** Unable to suspend main interpreter thread (" << std::dec << GetLastError() << L")"
				   << std::endl;
		}
	}

	stream << std::endl
		   << L"***** End of crash report *****" << std::endl
		   << std::endl;
	stream.flush();
}

std::wostream& CrashDump::OpenLog( const wchar_t* logPath, const wchar_t* imagePath, std::wofstream& fileStream )
{
	if( logPath == nullptr || !wcslen( logPath ) ) {
		// Write the dump to the errors file: the image's path with the extension .ERRORS
		std::wstring path( imagePath );
		size_t nameStart = path.find_last_of( L"\\/:" );
		nameStart = nameStart == std::wstring::npos ? 0 : nameStart + 1;
		size_t extStart = path.rfind( L'.' );
		if( extStart != std::wstring::npos && extStart >= nameStart )
			path.erase( extStart );
		s_logPath = path + L".ERRORS";
		logPath = s_logPath.c_str();
	}

	TraceFormatted( L"Dolphin: Writing dump to '%s'\n", logPath );

	// Write the log as UTF-8. (std::locale::empty() was a non-standard MSVC extension, removed in MSVC 14.5x.)
	// std::codecvt_utf8_utf16 is deprecated since C++17, with no standard replacement yet.
#pragma warning( suppress : 4996 )
	fileStream.imbue( std::locale( std::locale::classic(), new std::codecvt_utf8_utf16<wchar_t>() ) );
	// Open the error log for appending
	fileStream.open( logPath, std::ios::out | std::ios::app | std::ios::ate );
	if( fileStream.fail() ) {
		TraceFormatted( L"Dolphin: Unable to open crash dump log '%s', dump follows:\n\n", logPath );
		return Trace();
	}
	return fileStream;
}

void CrashDump::Write( EXCEPTION_POINTERS* pExceptionInfo, const wchar_t* imagePath )
{
	if( imagePath == nullptr ) {
		VirtualMachine* vm = VirtualMachine::Instance();
		imagePath = vm != nullptr ? vm->ImagePath().c_str() : L"";
	}
	std::wofstream fileStream;
	WriteReport( pExceptionInfo, OpenLog( nullptr, imagePath, fileStream ), DefaultStackDepth, DefaultWalkbackDepth );
}

void CrashDump::Request( const wchar_t* format, ... )
{
	wchar_t buf[ 1024 ];

	va_list args;
	va_start( args, format );
	::StringCbVPrintfW( buf, sizeof( buf ), format, args );
	va_end( args );

	ULONG_PTR eargs[ 1 ];
	eargs[ 0 ] = reinterpret_cast<ULONG_PTR>( &buf );
	RaiseException( static_cast<DWORD>( VmExceptions::DumpStatus ), 0, 1, eargs );
}

void CrashDump::WriteStatusOn( const wchar_t* msg, std::wostream& stream, size_t stackDepth, size_t walkbackDepth )
{
	stream << std::endl;
	WriteHeaderLine( stream, L"Dolphin Virtual Machine Dump Report" );

	// Dump the time and message
	{
		SYSTEMTIME stNow;
		GetLocalTime( &stNow );
		stream << std::endl
			   << std::endl
			   << stNow
			   << L": " << msg << std::endl
			   << std::endl;
	}

	Diagnostics::DumpContext( stream );
	stream << std::endl
		   << L"*----> Stack Back Trace <----*" << std::endl;
	Diagnostics::StackTraceOn( stream, walkbackDepth );
	Diagnostics::DumpStack( stream, stackDepth );

	stream << std::endl;
	WriteHeaderLine( stream, L"End of dump" );
	stream << std::endl;

	stream.flush();
}

void CrashDump::WriteStatus( const wchar_t* msg, const wchar_t* path, size_t stackDepth, size_t walkbackDepth )
{
	std::wofstream fileStream;
	WriteStatusOn( msg, OpenLog( path, VirtualMachine::Current().ImagePath().c_str(), fileStream ), stackDepth, walkbackDepth );
}

void CrashDump::TraceStatus( const wchar_t* format, ... )
{
	wchar_t buf[ 1024 ];

	va_list args;
	va_start( args, format );
	::StringCbVPrintfW( buf, sizeof( buf ), format, args );
	va_end( args );

	tracelock lock( Trace() );
	TraceStatusGuarded( buf );
}

void CrashDump::TraceStatusGuarded( const wchar_t* msg )
{
	__try {
		WriteStatusOn( msg, Trace(), 0, AllFrames );
	}
	// Used in exception handlers, so don't raise another exception
	__except( GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH ) {
		Trace() << L"***Access violation while writing the report" << std::endl;
	}
}
