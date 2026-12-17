#pragma once

// ErrorReport.h: messages to the user about errors, built from the VM's string
// resources (Res/Vm.rc) and shown in message boxes (ErrorReport.cpp). The
// messages are formatted by FormatMessage, so a resource string refers to its
// arguments as %1, %2, ... Stateless: each call formats into a buffer of its
// own, so it is safe on any thread.

#include <string>

class ErrorReport
{
public:
	// The VM's string resource resId, or an empty string if there is none
	static std::wstring ResourceString( int resId );

	// The application's title (the string resource IDS_APP_TITLE), or else the
	// path of the executable
	static std::wstring AppTitle();

	// The system's text for a Win32 error code
	static std::wstring ErrorText( DWORD win32ErrorCode );

	// The string resource promptId formatted with the arguments in args, as
	// passed to a variadic function, or an empty string if it can't be
	// formatted
	static std::wstring Format( int promptId, va_list args );

	// The string resource promptId formatted with the pointer-sized arguments
	// in the array args (such as an exception record's), or an empty string if
	// it can't be formatted
	static std::wstring FormatArray( int promptId, const ULONG_PTR* args );

	// Show the string resource promptId, formatted with the arguments, in a
	// task-modal message box captioned with the application's title. Answers
	// the button pressed (IDOK, ...), or -1 if the message couldn't be
	// formatted.
	static int ShowMessage( int promptId, UINT flags, ... );

	// Show the error message promptId, formatted with the arguments, in a
	// system-modal error box
	static void Report( int promptId, ... );

	// Report the error message promptId for a Win32 error. The message gets
	// three arguments: the error code, its text and arg.
	static void ReportWin32( int promptId, DWORD errorCode, const wchar_t* arg = nullptr );

private:
	static int ShowMessageV( int promptId, UINT flags, va_list args );

	// Format the string resource promptId with FormatMessageW, passing it
	// flags and args
	static std::wstring FormatResource( int promptId, DWORD flags, va_list* args );
};
