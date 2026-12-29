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
	if( !reader.Read( product ) )
		return Fail( errors.Messages().front(), image );
	if( product.packages.empty() || product.packages.front().name != "Dolphin" )
		return Fail( "the product doesn't start with the base package", image );

	VirtualMachine vm( arguments );
	if( !vm.StartEmpty( image.wstring() ) )
		return Fail( "the VM can't start with an empty object memory", image );
	KernelBuilder builder( product.packages.front(), errors, StartupExpression( image, sources ) );
	if( builder.Build() )
		builder.Start();

	// A class-side initialize that fails, or a method that doesn't compile, is
	// an error of the boot too
	std::string error;
	if( errors.Count() > 0 )
		error = errors.Messages().front();
	else if( !builder.FailedSteps().empty() )
		error = builder.FailedSteps().front().message + ": " + builder.FailedSteps().front().reason;
	else if( !builder.DeferredMethods().empty() ) {
		const KernelBuilder::DeferredMethod& deferred = builder.DeferredMethods().front();
		error = deferred.method->className + ( deferred.method->isMeta ? " class>>" : ">>" ) + deferred.method->selector + ": " + deferred.reason;
	}
	if( error.empty() )
		return vm.RunKernel();

	if( builder.IsStarted() )
		vm.ShutDown();
	return Fail( error, image );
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

int Bootstrap::Fail( std::string_view error, const std::filesystem::path& image )
{
	const std::string text = "Boot failed: " + std::string( error ) + "\r\n";
	Write( text );
	std::filesystem::path log = image;
	log.replace_extension( L".errors" );
	std::ofstream( log, std::ios::binary | std::ios::app ) << text;

	// An image of an earlier boot would seem to be the result of this one
	std::error_code ignored;
	std::filesystem::remove( image, ignored );
	for( const wchar_t* extension : { L".sml", L".chg" } ) {
		std::filesystem::path sources = image;
		std::filesystem::remove( sources.replace_extension( extension ), ignored );
	}
	return 1;
}
