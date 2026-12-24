// DolphinApp.cpp - The Dolphin.exe application (DolphinApp.h)
//
// The VM is built into this executable. It is run with either an image file as an argument or
// else the default image (Dolphin.img, or Image\Dolphin.img).

#include "pch.h"
#include "Ist.h"
#include "VirtualMachine.h"
#include "RcVm.h"
#include "ImageFile.h"
#include "DolphinApp.h"
#include "ErrorReport.h"
#include "BootCheck.h"
#include "Bootstrap.h"

DolphinApp::DolphinApp( HINSTANCE hInstance ) :
	m_hInstance( hInstance )
{
}

const wchar_t* DolphinApp::FindImageNameArg()
{
	// With no image argument, open Dolphin.img in the current folder or, failing that, in its Image subfolder (where the
	// images are kept in the source tree, run from its root folder).
	LPCWSTR szImage = ::GetFileAttributesW( L"Dolphin.img" ) == INVALID_FILE_ATTRIBUTES &&
							  ::GetFileAttributesW( L"Image\\Dolphin.img" ) != INVALID_FILE_ATTRIBUTES
						  ? L"Image\\Dolphin.img"
						  : L"Dolphin.img";

	for( auto i = 1; i < __argc; i++ ) {
		const wchar_t* arg = __wargv[ i ];
		wchar_t ch = *arg;
		if( ch != L'/' && ch != L'-' ) {
			szImage = __wargv[ i ];
			break;
		}
	}

	// The full path, however long: ask for its length first (which includes the terminating null), then fill it in.
	// Answer nullptr if it can't be determined.
	DWORD len = ::GetFullPathNameW( szImage, 0, nullptr, nullptr );
	if( len == 0 )
		return nullptr;
	m_imageName.resize( len );
	len = ::GetFullPathNameW( szImage, len, &m_imageName[ 0 ], nullptr );
	if( len == 0 || len >= m_imageName.size() )
		return nullptr;
	m_imageName.resize( len );
	return m_imageName.c_str();
}

int DolphinApp::Start()
{
	// -bootcheck reads the sources of the product instead of running an image,
	// -kernelcheck makes the kernel from them, and -bootstrap builds the image
	// from them
	for( auto i = 1; i < __argc; i++ ) {
		if( ::_wcsicmp( __wargv[ i ], L"-bootstrap" ) == 0 )
			return Bootstrap::Run( i + 1 < __argc ? __wargv[ i + 1 ] : nullptr );
		if( ::_wcsicmp( __wargv[ i ], L"-bootcheck" ) == 0 )
			return BootCheck::Run();
		if( ::_wcsicmp( __wargv[ i ], L"-kernelcheck" ) == 0 )
			return BootCheck::RunKernel( i + 1 < __argc ? __wargv[ i + 1 ] : nullptr );
	}

	const wchar_t* szImageName = FindImageNameArg();
	if( szImageName == nullptr ) {
		ErrorReport::Report( IDP_OPEN_IMAGE_FAILURE, L"" );
		return StartFailed;
	}

	// Open the image file, checking that the VM can load it
	ImageFile imageFile;
	if( !imageFile.Open( szImageName ) )
		return StartFailed;

	// The VM of this process. It lives until the image exits (or the process ends while the image runs).
	VirtualMachine vm;
	if( !vm.Load( imageFile ) )
		return StartFailed;

	// Once loaded, the image file is no longer needed and can be unmapped and closed.
	imageFile.Close();

	return vm.Run( 0 );
}
