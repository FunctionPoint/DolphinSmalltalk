// ErrorReport.cpp: messages to the user about errors (ErrorReport.h)

#include "pch.h"
#include "Ist.h"

#include "RcVm.h"
#include "ErrorReport.h"

// The longest message, in characters, that the functions here format
constexpr size_t MessageBufferSize = 1024;

// The string resource resId of module hMod, or an empty string
static std::wstring LoadResourceString( HMODULE hMod, int resId )
{
	// With a zero buffer size, LoadStringW answers a read-only pointer to the
	// resource itself, which isn't null-terminated
	const wchar_t* pResource = nullptr;
	int length = ::LoadStringW( hMod, resId, reinterpret_cast<LPWSTR>( &pResource ), 0 );
	return length > 0 ? std::wstring( pResource, length ) : std::wstring();
}

std::wstring ErrorReport::ResourceString( int resId )
{
	return LoadResourceString( ModuleInfo::Resources(), resId );
}

std::wstring ErrorReport::AppTitle()
{
	HMODULE hExe = ::GetModuleHandleW( nullptr );
	std::wstring appTitle = LoadResourceString( hExe, IDS_APP_TITLE );
	return appTitle.empty() ? ModuleInfo::FilePath( hExe ) : appTitle;
}

std::wstring ErrorReport::ErrorText( DWORD win32ErrorCode )
{
	wchar_t buffer[ MessageBufferSize ] = L"";
	::FormatMessageW( FORMAT_MESSAGE_FROM_SYSTEM, nullptr, win32ErrorCode, 0, buffer, MessageBufferSize, nullptr );
	return buffer;
}

std::wstring ErrorReport::FormatResource( int promptId, DWORD flags, va_list* args )
{
	std::wstring format = ResourceString( promptId );
	wchar_t buffer[ MessageBufferSize ];
	DWORD length = ::FormatMessageW( FORMAT_MESSAGE_FROM_STRING | flags, format.c_str(), 0, 0, buffer, MessageBufferSize, args );
	return std::wstring( buffer, length );
}

std::wstring ErrorReport::Format( int promptId, va_list args )
{
	return FormatResource( promptId, 0, &args );
}

std::wstring ErrorReport::FormatArray( int promptId, const ULONG_PTR* args )
{
	// With FORMAT_MESSAGE_ARGUMENT_ARRAY, FormatMessageW takes the array in
	// place of the va_list
	return FormatResource( promptId, FORMAT_MESSAGE_ARGUMENT_ARRAY, reinterpret_cast<va_list*>( const_cast<ULONG_PTR*>( args ) ) );
}

int ErrorReport::ShowMessageV( int promptId, UINT flags, va_list args )
{
	std::wstring message = Format( promptId, args );
	if( message.empty() )
		return -1;
	std::wstring appTitle = AppTitle();
	return ::MessageBoxW( nullptr, message.c_str(), appTitle.c_str(), flags | MB_TASKMODAL );
}

int ErrorReport::ShowMessage( int promptId, UINT flags, ... )
{
	va_list args;
	va_start( args, flags );
	int result = ShowMessageV( promptId, flags, args );
	va_end( args );
	return result;
}

void ErrorReport::Report( int promptId, ... )
{
	va_list args;
	va_start( args, promptId );
	ShowMessageV( promptId, MB_SETFOREGROUND | MB_ICONHAND | MB_SYSTEMMODAL, args );
	va_end( args );
}

void ErrorReport::ReportWin32( int promptId, DWORD errorCode, const wchar_t* arg )
{
	std::wstring errorText = ErrorText( errorCode );
	Report( promptId, errorCode, errorText.c_str(), arg );
}
