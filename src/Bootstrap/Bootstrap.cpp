// Bootstrap.cpp: the mode -bootstrap of Dolphin.exe (Bootstrap.h)
//
// The first process of the kernel runs BootSessionManager class>>bootstrap:,
// which starts the session as that of a saved image. Its main process files in
// Image\Bootstrap.st, which boots the product and saves the image.

#include "pch.h"
#include "Ist.h"
#include "Bootstrap.h"
#include "KernelBuilder.h"
#include "ProductReader.h"
#include "VirtualMachine.h"

#include <fstream>
#include <sstream>

int Bootstrap::Run( const std::vector<std::wstring>& arguments, size_t first )
{
	bool hasName;
	const std::filesystem::path image = Image( arguments, first, hasName );
	const ProductSources sources = Sources( arguments, hasName ? first + 1 : first );
	ReadErrors errors;
	ProductDescription product;
	ProductReader reader( InstallationFolder(), sources, errors );
	reader.Read( product );
	if( product.packages.empty() || product.packages.front().name != "Dolphin" ) {
		Report( "The product doesn't start with the base package\r\n", image );
		return static_cast<int>( std::min<size_t>( errors.Count(), INT_MAX - 1 ) ) + 1;
	}

	VirtualMachine vm( arguments );
	if( !vm.StartEmpty( image.wstring() ) )
		return 1;
	KernelBuilder builder( product.packages.front(), errors, StartupExpression( image, sources ) );
	if( builder.Build() )
		builder.Start();

	// A class-side initialize that fails, or a method that doesn't compile, is
	// an error of the boot too
	std::ostringstream out;
	for( const auto& message : errors.Messages() )
		out << message << "\r\n";
	for( const auto& each : builder.FailedSteps() )
		out << each.message << ": " << each.reason << "\r\n";
	for( const auto& each : builder.DeferredMethods() )
		out << each.method->className << ( each.method->isMeta ? " class>>" : ">>" ) << each.method->selector << ": " << each.reason << "\r\n";
	const size_t errorCount = errors.Count() + builder.FailedSteps().size() + builder.DeferredMethods().size();
	if( errorCount == 0 )
		return vm.RunKernel();

	Report( out.str(), image );
	if( builder.IsStarted() )
		vm.ShutDown();
	return static_cast<int>( std::min<size_t>( errorCount, INT_MAX ) );
}

std::filesystem::path Bootstrap::Image( const std::vector<std::wstring>& arguments, size_t first, bool& hasName )
{
	hasName = first < arguments.size() && IsName( arguments[ first ] );
	return hasName ? std::filesystem::absolute( arguments[ first ] ) : InstallationFolder() / L"Image" / L"Dolphin.img";
}

ProductSources Bootstrap::Sources( const std::vector<std::wstring>& arguments, size_t first )
{
	ProductSources sources;
	for( size_t i = first; i < arguments.size(); i++ ) {
		if( IsName( arguments[ i ] ) )
			sources.folders.push_back( arguments[ i ] );
		else if( ::_wcsicmp( arguments[ i ].c_str() + 1, L"notests" ) == 0 )
			sources.skipsTests = true;
	}
	return sources;
}

bool Bootstrap::IsName( const std::wstring& argument )
{
	return !argument.empty() && argument[ 0 ] != L'-' && argument[ 0 ] != L'/';
}

namespace {
// A Smalltalk String literal of path, with each quote doubled
std::string StringLiteral( const std::filesystem::path& path )
{
	std::string literal = "'";
	for( const char8_t each : path.u8string() ) {
		if( each == u8'\'' )
			literal += '\'';
		literal += static_cast<char>( each );
	}
	return literal + "'";
}
}

std::string Bootstrap::StartupExpression( const std::filesystem::path& image, const ProductSources& sources )
{
	// The session reads the product again, from the same folders
	std::string folders;
	for( const auto& each : ProductReader::Folders( sources ) )
		folders += ' ' + StringLiteral( each );
	return "BootSessionManager bootstrap: " + StringLiteral( image ) + " folders: #(" + folders + " ) skipTests: " +
		( sources.skipsTests ? "true" : "false" );
}

std::filesystem::path Bootstrap::InstallationFolder()
{
	std::wstring name( MAX_PATH, L'\0' );
	for( ;; ) {
		DWORD length = ::GetModuleFileNameW( nullptr, name.data(), static_cast<DWORD>( name.size() ) );
		if( length < name.size() ) {
			name.resize( length );
			break;
		}
		name.resize( name.size() * 2 );
	}
	std::filesystem::path folder = std::filesystem::path( name ).parent_path();
	if( ::_wcsicmp( folder.filename().c_str(), L"bin" ) == 0 )
		folder = folder.parent_path();
	return folder;
}

void Bootstrap::Write( std::string_view text )
{
	HANDLE handle = ::GetStdHandle( STD_OUTPUT_HANDLE );
	if( handle == nullptr || handle == INVALID_HANDLE_VALUE )
		return;
	while( !text.empty() ) {
		DWORD written = 0;
		DWORD size = static_cast<DWORD>( std::min<size_t>( text.size(), 1 << 20 ) );
		if( !::WriteFile( handle, text.data(), size, &written, nullptr ) || written == 0 )
			return;
		text.remove_prefix( written );
	}
}

void Bootstrap::Report( std::string_view text, const std::filesystem::path& image )
{
	Write( text );
	std::filesystem::path log = image;
	log.replace_extension( L".errors" );
	std::ofstream file( log, std::ios::binary | std::ios::app );
	file << text;
}
