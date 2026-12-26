#pragma once

// ProductReader.h: reading the packages of the product from the sources, in
// the order in which they load (ProductReader.cpp)

#include "ProductDescription.h"
#include "ReadErrors.h"

#include <filesystem>
#include <string>
#include <vector>

class ProductReader
{
public:
	ProductReader( const std::filesystem::path& root, ReadErrors& errors );

	// Read the base package and every package file under the folder
	// Smalltalk. Answers false if there were errors.
	bool Read( ProductDescription& product );

private:
	// Put the packages in the order in which they load
	void Order( std::vector<PackageDescription>& listed, ProductDescription& product );
	void CheckManualPrerequisites( const ProductDescription& product );
	void CheckMethodOwners( const ProductDescription& product );
	void CheckScripts( const ProductDescription& product );
	// The package files under folder, relative to the root, sorted by path
	std::vector<std::filesystem::path> PackageFiles( const std::filesystem::path& folder );

	static std::wstring Key( const std::filesystem::path& file );

	std::filesystem::path m_root;
	ReadErrors& m_errors;
};
