#pragma once

// ModuleInfo.h: finding a module (the executable or a DLL) and its file, and the VM's own module and version
// (ModuleInfo.cpp). Ist.h includes this header, so all VM sources see it.

class ModuleInfo
{
public:
	// The module whose image holds the code or data at an address (a function or a variable)
	template <typename T>
	static HMODULE Containing( T* address )
	{
		return ContainingAddress( reinterpret_cast<const void*>( address ) );
	}

	// The module that contains the VM (Dolphin.exe)
	static HMODULE Vm();

	// The C runtime library that the VM uses, which the image then uses too
	static HMODULE Crt();

	// The module that holds the VM's and the compiler's resources (string
	// tables, icons, the version resource): the executable
	static HMODULE Resources();

	// The full path of a module's file, however long, or empty on failure
	static std::wstring FilePath( HMODULE hModule );

	// The fixed part of the VM's version resource. Answers false, leaving versionInfo unchanged, if it can't be read.
	static bool VmVersion( VS_FIXEDFILEINFO& versionInfo );

	// The product version string of the VM's version resource (for example
	// 7.5.0), or empty if it can't be read
	static std::wstring VmProductVersion();

private:
	static HMODULE ContainingAddress( const void* address );

	// The VM's version resource, as GetFileVersionInfoW reads it from the
	// executable, or empty if it can't be read
	static std::vector<uint8_t> VmVersionResource();
};
