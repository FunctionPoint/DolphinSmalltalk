#pragma once

// Bootstrap.h: the mode -bootstrap of Dolphin.exe, which builds the product
// image from the sources alone (Bootstrap.cpp)

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

class Bootstrap
{
public:
	// Make the kernel from the base package in an empty object memory, start
	// the VM on it, and run the session that boots the product and saves it as
	// the image imageName, by default Image\Dolphin.img in the installation
	// folder. The errors of the kernel go to the standard output and to the
	// image's errors file, where the session's errors go too. Answer the exit
	// code: the number of errors of the kernel, or else that of the session.
	// arguments is the command line, for the VM.
	static int Run( const std::vector<std::wstring>& arguments, const wchar_t* imageName );

	// The expression that the first process of the kernel evaluates to start
	// the session that boots the product and saves it as image
	static std::string StartupExpression( const std::filesystem::path& image );

	// The folder of Dolphin.exe, or its parent if that is called bin
	static std::filesystem::path InstallationFolder();

	// Write text to the standard output. Dolphin.exe is a GUI program, so it
	// goes nowhere unless the standard output is redirected.
	static void Write( std::string_view text );

private:
	static void Report( std::string_view text, const std::filesystem::path& image );
};
