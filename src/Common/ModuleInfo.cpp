// ModuleInfo.cpp: finding a module and its file, and the VM's own module and version (ModuleInfo.h)

#include "pch.h"
#include "Ist.h"

#pragma comment( lib, "version.lib" )

#include "ModuleInfo.h"
#include "ObjectPrinter.h"

HMODULE ModuleInfo::ContainingAddress( const void* address )
{
	// The allocation base of a module's code or data is the module's handle (see MSJ May 1996)
	MEMORY_BASIC_INFORMATION mbi;
	::VirtualQuery( address, &mbi, sizeof( mbi ) );
	return HMODULE( mbi.AllocationBase );
}

HMODULE ModuleInfo::Vm()
{
	return Containing( &Vm );
}

HMODULE ModuleInfo::Crt()
{
	return Containing( atoi );
}

HMODULE ModuleInfo::Resources()
{
	return ::GetModuleHandleW( nullptr );
}

std::wstring ModuleInfo::FilePath( HMODULE hModule )
{
	// GetModuleFileNameW truncates the path if the buffer is too small (and then answers the buffer size), so try again
	// with a larger buffer until it fits. Long paths are at most 32767 characters.
	std::wstring path( MAX_PATH, L'\0' );
	for( ;; ) {
		DWORD len = ::GetModuleFileNameW( hModule, &path[ 0 ], static_cast<DWORD>( path.size() ) );
		if( len == 0 )
			return std::wstring();
		if( len < path.size() ) {
			path.resize( len );
			return path;
		}
		if( path.size() > 0x10000 )
			return std::wstring();
		path.resize( path.size() * 2 );
	}
}

std::vector<uint8_t> ModuleInfo::VmVersionResource()
{
	std::wstring vmPath = FilePath( Vm() );
	DWORD handle;
	DWORD size = ::GetFileVersionInfoSizeW( vmPath.c_str(), &handle );
	if( size == 0 ) {
		Trace() << L"Fail to get ver info size for '" << vmPath << L"' (" << ::GetLastError() << L')' << std::endl;
		return {};
	}

	std::vector<uint8_t> data( size );
	if( !::GetFileVersionInfoW( vmPath.c_str(), 0, size, data.data() ) ) {
		Trace() << L"Fail to get ver info for '" << vmPath << L"' (" << ::GetLastError() << L')' << std::endl;
		return {};
	}
	return data;
}

bool ModuleInfo::VmVersion( VS_FIXEDFILEINFO& versionInfo )
{
	std::vector<uint8_t> data = VmVersionResource();
	if( data.empty() )
		return false;

	void* fixedInfo = nullptr;
	UINT length = 0;
	if( !::VerQueryValueW( data.data(), L"\\", &fixedInfo, &length ) || length != sizeof( VS_FIXEDFILEINFO ) )
		return false;
	memcpy( &versionInfo, fixedInfo, sizeof( VS_FIXEDFILEINFO ) );
	return true;
}

std::wstring ModuleInfo::VmProductVersion()
{
	std::vector<uint8_t> data = VmVersionResource();
	if( data.empty() )
		return std::wstring();

	wchar_t* version = nullptr;
	UINT length = 0;
	if( !::VerQueryValueW( data.data(), L"\\StringFileInfo\\040904e4\\ProductVersion", reinterpret_cast<void**>( &version ), &length ) || version == nullptr )
		return std::wstring();
	return std::wstring( version, ::wcsnlen( version, length ) );
}
