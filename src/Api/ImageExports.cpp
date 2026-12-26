/*
================
ImageExports.cpp
================
The functions Dolphin.exe exports only for the image, which calls them through VMLibrary (or CompilerLibrary). Each is
either a small helper of its own or a thin forward to the part of the VM that does the work. Vm.def lists every export,
these and the ones that are the VM's own functions or data (window procedures, callback entry points, the COM vtable),
whose addresses the image uses directly and which so can't be forwarded. The exports that enter the compiler are in
CompilerExports.cpp.

The names and calling conventions must match the image's declarations (VMLibrary.cls, CompilerLibrary.cls).
*/

#include "pch.h"
#include "Ist.h"

#ifndef _DEBUG
// #pragma optimize("s", on)
#pragma auto_inline( off )
#endif

#include "Interpreter.h"
#include "BytePrimitives.h"
#include "ImageExports.h"
#include "CrashDump.h"
#include "VirtualMachine.h"

extern "C" {

///////////////////////////////////////////////////////////////////////////////
// Data the image looks up by name (ImageExports.h)

unsigned int AnsiCodePage;
wchar_t UnicodeDefaultChar;
// This is deliberately uninitialized so as not to reserve any space in the executable
VtableThunk* Vtable[ VtableSize ];

///////////////////////////////////////////////////////////////////////////////
// Conversions for the external call primitives: these let the image use the external call's type conversions on
// values it already has

// Answers its argument, all of the register (so a pointer too)
uintptr_t AnswerDWORD( uintptr_t arg )
{
	return arg;
}

uint64_t AnswerQWORD( uint64_t arg )
{
	return arg;
}

// Answers its two arguments as one 64-bit value: low is the low half, high the
// high half
uint64_t MakeQWORD( uint32_t low, uint32_t high )
{
	return ( static_cast<uint64_t>( high ) << 32 ) | low;
}

// This struct is more than 8 bytes long, so the compiler has only one way to return it (through a hidden pointer)
struct DQWORD {
	uint32_t dw1;
	uint32_t dw2;
	uint32_t dw3;
	uint32_t dw4;
};

DQWORD AnswerDQWORD( uint32_t dw1, uint32_t dw2, uint32_t dw3, uint32_t dw4 )
{
	return DQWORD{ dw1, dw2, dw3, dw4 };
}

///////////////////////////////////////////////////////////////////////////////
// CRT access. Since VS2015 some CRT functions and variables that the C runtime DLL used to export are inlined, or
// exported under undocumented names. So that the image doesn't depend on those, the VM exports them.

// The command line that the VM was started with (VirtualMachine::Arguments), the program's name first
int argc()
{
	return static_cast<int>( VirtualMachine::Current().Arguments().size() );
}

const wchar_t* const* wargv()
{
	return VirtualMachine::Current().ArgumentPointers();
}

// The old stdio _iob stuff is no longer supported in a compatible way. Rather than introduce an image side dependency
// on the undocumented _acrt_iob_func export, these answer each of the standard I/O streams.

FILE* StdIn()
{
	return stdin;
}

FILE* StdOut()
{
	return stdout;
}

FILE* StdErr()
{
	return stderr;
}

///////////////////////////////////////////////////////////////////////////////
// Forwards to the VM

// The hash of a run of bytes, as the String hash primitives compute it (StringPrimitives.cpp)
SmallInteger HashBytes( const uint8_t* bytes, size_t size )
{
	return bytes != nullptr ? BytePrimitives::HashBytes( bytes, size ) : 0;
}

// Whether the user has pressed the interrupt hot key (InputSampler.cpp). A 32-bit BOOL, which is what the image's bool
// type reads; a C++ bool sets only the low byte of the result.
BOOL IsUserBreakRequested()
{
	return InputSampler::IsUserBreakRequested() ? TRUE : FALSE;
}

// Write a dump of the VM's state, headed by a message, to the log file at szPath (or the default crash log). A
// depth of -1 means all of the frames.
void Dump( const wchar_t* szMsg, const wchar_t* szPath, int nStackDepth, int nWalkbackDepth )
{
	CrashDump::WriteStatus( szMsg, szPath, static_cast<size_t>( nStackDepth ), static_cast<size_t>( nWalkbackDepth ) );
}

// Write a dump of the VM's state, headed by a message, to the trace stream. Exported as DebugDump. The VM's own
// CrashDump::TraceStatus formats its message like printf; this one takes the message as it is, so a % in it does no harm.
void DebugDumpMessage( const wchar_t* szMsg )
{
	CrashDump::TraceStatus( L"%s", szMsg );
}

///////////////////////////////////////////////////////////////////////////////
// The Windows event log

// Register szSource as an event source of the Application event log, with the VM as its message file, if it isn't
// registered yet, and answer a handle to it. Falls back to the source "Dolphin" if it can't be registered (that needs
// administrator rights).
HANDLE RegisterAsEventSource( const wchar_t* szSource )
{
	std::wstring eventLogKey = L"SYSTEM\\CurrentControlSet\\Services\\EventLog\\Application\\";
	eventLogKey += szSource;
	const wchar_t* szSrc = szSource;

	HKEY hKey;
	if( ::RegOpenKeyExW( HKEY_LOCAL_MACHINE, eventLogKey.c_str(), 0, KEY_READ, &hKey ) == ERROR_SUCCESS )
		::RegCloseKey( hKey );
	else if( ::RegCreateKeyExW( HKEY_LOCAL_MACHINE, eventLogKey.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE, KEY_READ | KEY_WRITE, nullptr, &hKey, nullptr ) == ERROR_SUCCESS ) {
		std::wstring vmFileName = ModuleInfo::FilePath( ModuleInfo::Vm() );
		::RegSetValueExW( hKey, L"EventMessageFile", 0, REG_SZ, reinterpret_cast<const BYTE*>( vmFileName.c_str() ), static_cast<DWORD>( ( vmFileName.size() + 1 ) * sizeof( wchar_t ) ) );
		DWORD typesSupported = EVENTLOG_SUCCESS | EVENTLOG_ERROR_TYPE | EVENTLOG_WARNING_TYPE | EVENTLOG_INFORMATION_TYPE;
		::RegSetValueExW( hKey, L"TypesSupported", 0, REG_DWORD, reinterpret_cast<const BYTE*>( &typesSupported ), sizeof( typesSupported ) );
		::RegCloseKey( hKey );
	} else
		szSrc = L"Dolphin";

	return ::RegisterEventSourceW( nullptr, szSrc );
}

} // extern "C"

// _snprintf_s is inlined. This forces a non-inline copy, which Vm.def exports.
int( *reifySnprintf )( char*, size_t, size_t, const char*, ... ) = &_snprintf_s;
