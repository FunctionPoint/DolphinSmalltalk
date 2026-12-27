#pragma once

// Bootstrap.h: the mode -bootstrap of Dolphin.exe, which builds the product
// image from the sources alone (Bootstrap.cpp)

#include "ProductSources.h"

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

class Bootstrap
{
public:
	// Make the kernel from the base package in an empty object memory, start
	// the VM on it, and run the session that boots the product and saves it as
	// an image. The arguments from first on are those of -bootstrap: the image,
	// by default Image\Dolphin.img in the installation folder, then the
	// sources (Sources). The errors of the kernel go to the standard output and
	// to the image's errors file, where the session's errors go too. Answer the
	// exit code: the number of errors of the kernel, or else that of the
	// session. arguments is the command line, for the VM.
	static int Run( const std::vector<std::wstring>& arguments, size_t first );

	// The image that the arguments from first on name: the first of them if it
	// is a name, else Image\Dolphin.img in the installation folder. hasName says
	// which.
	static std::filesystem::path Image( const std::vector<std::wstring>& arguments, size_t first, bool& hasName );

	// The sources that the arguments from first on name: each that is a name is
	// a folder of the product, and the option -notests skips the tests
	static ProductSources Sources( const std::vector<std::wstring>& arguments, size_t first );

	// Whether argument is a name rather than an option, which starts with - or /
	static bool IsName( const std::wstring& argument );

	// The expression that the first process of the kernel evaluates to start
	// the session that boots the product from sources and saves it as image
	static std::string StartupExpression( const std::filesystem::path& image, const ProductSources& sources );

	// The folder of Dolphin.exe, or its parent if that is called bin
	static std::filesystem::path InstallationFolder();

	// Write text to the standard output. Dolphin.exe is a GUI program, so it
	// goes nowhere unless the standard output is redirected.
	static void Write( std::string_view text );

private:
	static void Report( std::string_view text, const std::filesystem::path& image );
};
