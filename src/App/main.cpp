// main.cpp - Entry point of Dolphin.exe, the development system: runs the application (DolphinApp.cpp)

#include "pch.h"
#include "Ist.h"
#include "DolphinApp.h"
#include "FaultHandler.h"

#pragma comment( linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='amd64' publicKeyToken='6595b64144ccf1df'\"" )

/////////////////////////////////////////////////////////////////////

// Replaces the CRT's _matherr, so it must stay a global function.
// Currently this behaves in the same way as the default _matherr function.
// This can be used for debugging.

int _matherr( _Inout_ struct _exception* except )
{
	UNREFERENCED_PARAMETER( except );
	return 0;
}

/////////////////////////////////////////////////////////////////////

int APIENTRY
wWinMain( _In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nShowCmd )
{
	UNREFERENCED_PARAMETER( hPrevInstance );
	// The CRT has already split the command line into __wargv
	UNREFERENCED_PARAMETER( lpCmdLine );
	UNREFERENCED_PARAMETER( nShowCmd );

#ifdef _DEBUG
	FaultHandler::RedirectAssertions();
#endif

	HRESULT hResult = ::CoInitialize( NULL );
	if( FAILED( hResult ) )
		return hResult;

	int nReturn;
	{
		// In its own scope, so that app is destroyed before COM is uninitialised
		DolphinApp app( hInstance );
		nReturn = app.Start( std::vector<std::wstring>( __wargv, __wargv + __argc ) );
	}
	::CoUninitialize();
	return nReturn;
}
