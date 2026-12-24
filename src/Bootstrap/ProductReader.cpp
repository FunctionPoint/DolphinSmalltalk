// ProductReader.cpp: reading the packages of the product from the sources
// (ProductReader.h)
//
// Smalltalk\Product.txt lists the package files, relative to the installation
// folder, one to a line; empty lines and lines that start with # don't count.
// The first is the base package, which has no package file of its own. The
// packages load in the order of the list, but each after its prerequisites,
// as Package manager install: loads them.

#include "pch.h"
#include "Ist.h"
#include "ProductReader.h"
#include "ChunkFile.h"
#include "PackageReader.h"

#include <map>
#include <set>

ProductReader::ProductReader( const std::filesystem::path& root, ReadErrors& errors ) :
	m_root( root ),
	m_errors( errors )
{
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
	size_t errorCount = m_errors.Count();
	const std::filesystem::path list = std::filesystem::path( "Smalltalk" ) / "Product.txt";
	std::string text;
	if( !ChunkFile::ReadText( m_root, list, m_errors, text ) )
		return false;

	PackageReader reader( m_root, m_errors );
	std::vector<PackageDescription> listed;
	std::istringstream lines( text );
	std::string line;
	int lineNumber = 0;
	while( std::getline( lines, line ) ) {
		lineNumber++;
		if( line.ends_with( '\r' ) )
			line.pop_back();
		if( line.empty() || line.starts_with( '#' ) )
			continue;
		std::filesystem::path file( line );
		if( file.extension() != ".pax" ) {
			m_errors.Add( list, lineNumber, "not a package file: " + line );
			continue;
		}
		PackageDescription package {};
		if( listed.empty() )
			reader.ReadBase( file.parent_path(), package );
		else
			reader.Read( file, package );
		listed.push_back( std::move( package ) );
	}
	if( listed.empty() ) {
		m_errors.Add( list, 0, "lists no packages" );
		return false;
	}
	Order( listed, product );
	CheckManualPrerequisites( product );
	return m_errors.Count() == errorCount;
}

void ProductReader::Order( std::vector<PackageDescription>& listed, ProductDescription& product )
{
	std::map<std::wstring, size_t> indices;
	std::set<std::string> names;
	for( size_t i = 0; i < listed.size(); i++ ) {
		if( !indices.emplace( Key( listed[ i ].file ), i ).second )
			m_errors.Add( listed[ i ].file, 0, "is listed twice" );
		if( !names.insert( listed[ i ].name ).second )
			m_errors.Add( listed[ i ].file, 0, "a package with the name " + listed[ i ].name + " is listed twice" );
	}

	// Depth first, from each package in the order of the list to its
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
