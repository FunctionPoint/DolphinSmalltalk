// ProductReader.cpp: reading the packages of the product from the sources
// (ProductReader.h)
//
// The product holds every package in its folders and their subfolders, but
// none in a folder called Tests if the sources skip the tests. The base package
// comes first; it has no package file of its own, but is the folder
// Smalltalk\Dolphin\Base. The other packages are their package files (.pax),
// sorted by path. The packages load in that order, but each after its
// prerequisites, as Package manager install: loads them.

#include "pch.h"
#include "Ist.h"
#include "ProductReader.h"
#include "PackageReader.h"

#include <map>
#include <set>

ProductReader::ProductReader( const std::filesystem::path& root, const ProductSources& sources, ReadErrors& errors ) :
	m_root( root ),
	m_sources( sources ),
	m_errors( errors )
{
}

std::vector<std::filesystem::path> ProductReader::Folders( const ProductSources& sources )
{
	const std::filesystem::path runtime = std::filesystem::path( "Smalltalk" ) / "Dolphin";
	if( sources.folders.empty() )
		return { "Smalltalk" };
	std::vector<std::filesystem::path> folders { runtime };
	for( const auto& each : sources.folders ) {
		if( Key( each ) != Key( runtime ) )
			folders.push_back( each );
	}
	return folders;
}

std::wstring ProductReader::Key( const std::filesystem::path& file )
{
	// Windows doesn't distinguish the case of paths, so compare them in lower
	// case
	std::wstring text = file.lexically_normal().wstring();
	std::transform( text.begin(), text.end(), text.begin(), ::towlower );
	return text;
}

bool ProductReader::Read( ProductDescription& product )
{
	// The reading stops at the first package with errors, and the checks of the
	// whole product at the first that finds any
	const size_t errorCount = m_errors.Count();
	const auto hasErrors = [ & ] { return m_errors.Count() != errorCount; };
	PackageReader reader( m_root, m_errors );
	std::vector<PackageDescription> listed;
	PackageDescription base {};
	reader.ReadBase( std::filesystem::path( "Smalltalk" ) / "Dolphin" / "Base", base );
	listed.push_back( std::move( base ) );
	const std::vector<std::filesystem::path> files = PackageFiles();
	if( hasErrors() )
		return false;
	for( const auto& file : files ) {
		PackageDescription package {};
		reader.Read( file, package );
		// The image names a package after its package file
		if( !package.name.empty() && package.name != file.stem().string() )
			m_errors.Add( file, 0, "the package's name " + package.name + " isn't that of its package file" );
		if( hasErrors() )
			return false;
		listed.push_back( std::move( package ) );
	}
	Order( listed, product );
	if( hasErrors() )
		return false;
	CheckManualPrerequisites( product );
	if( hasErrors() )
		return false;
	CheckMethodOwners( product );
	if( hasErrors() )
		return false;
	CheckScripts( product );
	return !hasErrors();
}

std::vector<std::filesystem::path> ProductReader::PackageFiles()
{
	std::vector<std::filesystem::path> files;
	for( const auto& folder : Folders( m_sources ) )
		AddPackageFiles( folder, files );
	std::sort( files.begin(), files.end(), [ & ]( const auto& a, const auto& b ) { return Key( a ) < Key( b ); } );
	// Folders may overlap
	files.erase( std::unique( files.begin(), files.end(), [ & ]( const auto& a, const auto& b ) { return Key( a ) == Key( b ); } ), files.end() );
	return files;
}

void ProductReader::AddPackageFiles( const std::filesystem::path& folder, std::vector<std::filesystem::path>& files )
{
	const std::filesystem::path start = ( m_root / folder ).lexically_normal();
	if( !std::filesystem::is_directory( start ) ) {
		m_errors.Add( folder, 0, "isn't a folder" );
		return;
	}
	std::error_code error;
	std::filesystem::recursive_directory_iterator entries( start, error );
	for( ; !error && entries != std::filesystem::recursive_directory_iterator(); entries.increment( error ) ) {
		const std::filesystem::path& path = entries->path();
		if( entries->is_directory() ) {
			if( m_sources.skipsTests && Key( path.filename() ) == L"tests" )
				entries.disable_recursion_pending();
		}
		else if( entries->is_regular_file() && Key( path.extension() ) == L".pax" ) {
			// A folder outside the root, on another drive, keeps its full path
			std::filesystem::path relative = path.lexically_relative( m_root );
			files.push_back( relative.empty() ? path : relative );
		}
	}
	if( error )
		m_errors.Add( folder, 0, "can't list the package files: " + error.message() );
}

void ProductReader::Order( std::vector<PackageDescription>& listed, ProductDescription& product )
{
	std::map<std::wstring, size_t> indices;
	std::set<std::string> names;
	for( size_t i = 0; i < listed.size(); i++ ) {
		if( !indices.emplace( Key( listed[ i ].file ), i ).second )
			m_errors.Add( listed[ i ].file, 0, "is read twice" );
		if( !names.insert( listed[ i ].name ).second )
			m_errors.Add( listed[ i ].file, 0, "a package with the name " + listed[ i ].name + " is in the product twice" );
	}

	// Depth first, from each package in the order of the product to its
	// prerequisites in the order of its package file
	enum class State
	{
		Unvisited,
		Visiting,
		Loaded
	};
	std::vector<State> states( listed.size(), State::Unvisited );
	std::vector<size_t> order;
	std::function<void( size_t )> visit = [ & ]( size_t i ) {
		states[ i ] = State::Visiting;
		const PackageDescription& package = listed[ i ];
		for( const auto& name : package.prerequisites ) {
			auto found = indices.find( Key( package.file.parent_path() / ( name + ".pax" ) ) );
			if( found == indices.end() ) {
				m_errors.Add( package.file, 0, "the prerequisite " + name + " isn't a package of the product" );
				continue;
			}
			if( states[ found->second ] == State::Visiting )
				m_errors.Add( package.file, 0, "the prerequisite " + name + " needs this package itself" );
			else if( states[ found->second ] == State::Unvisited )
				visit( found->second );
		}
		states[ i ] = State::Loaded;
		order.push_back( i );
	};
	for( size_t i = 0; i < listed.size(); i++ ) {
		if( states[ i ] == State::Unvisited )
			visit( i );
	}
	for( size_t i : order )
		product.packages.push_back( std::move( listed[ i ] ) );
}

void ProductReader::CheckManualPrerequisites( const ProductDescription& product )
{
	std::set<std::string> names;
	for( const auto& package : product.packages )
		names.insert( package.name );
	for( const auto& package : product.packages ) {
		for( const auto& name : package.manualPrerequisites ) {
			if( !names.contains( name ) )
				m_errors.Add( package.file, 0, "the manual prerequisite " + name + " isn't a package of the product" );
		}
	}
}

void ProductReader::CheckMethodOwners( const ProductDescription& product )
{
	// A method belongs to one package. Another package that defines it too
	// would replace it, depending on which of them loads last.
	std::map<std::string, const PackageDescription*> owners;
	auto check = [ & ]( const PackageDescription& package, const MethodSource& method ) {
		std::string name = method.className + ( method.isMeta ? " class>>" : ">>" ) + method.selector;
		auto [ found, added ] = owners.emplace( name, &package );
		if( !added && found->second != &package )
			m_errors.Add( method.file, method.line, name + " is a method of the package " + found->second->name + " too" );
	};
	for( const auto& package : product.packages ) {
		for( const auto& method : package.methods )
			check( package, method );
		for( const auto& method : package.body.methods )
			check( package, method );
	}
}

void ProductReader::CheckScripts( const ProductDescription& product )
{
	// The one-pass build runs no install scripts: a package does that work in
	// the class-side initialize methods of its classes, or in boot
	for( const auto& package : product.packages ) {
		for( const auto& [ name, script ] : package.scripts ) {
			if( name == "preinstall" || name == "postinstall" )
				m_errors.Add( package.file, 0, "has an install script (" + name + ")" );
		}
	}
}
