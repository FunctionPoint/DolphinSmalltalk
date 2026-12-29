#pragma once

// ProductReader.h: reading the packages of the product from the sources, in
// the order in which they load (ProductReader.cpp)

#include "ProductDescription.h"
#include "ProductSources.h"
#include "ReadErrors.h"

#include <filesystem>
#include <string>
#include <vector>

class ProductReader
{
public:
	ProductReader( const std::filesystem::path& root, const ProductSources& sources, ReadErrors& errors );

	// Read the base package and every package file in the folders of the
	// sources and their subfolders. Answers false if there were errors: then
	// the errors hold those of the first package or check that had any, and
	// the product is incomplete.
	bool Read( ProductDescription& product );

	// The folders that sources means: Smalltalk\Dolphin and the folders that
	// it names, or the whole folder Smalltalk if it names none
	static std::vector<std::filesystem::path> Folders( const ProductSources& sources );

private:
	// Put the packages in the order in which they load
	void Order( std::vector<PackageDescription>& listed, ProductDescription& product );
	void CheckManualPrerequisites( const ProductDescription& product );
	void CheckMethodOwners( const ProductDescription& product );
	void CheckScripts( const ProductDescription& product );
	// The package files in the folders, relative to the root if they are in
	// it, sorted by path
	std::vector<std::filesystem::path> PackageFiles();
	void AddPackageFiles( const std::filesystem::path& folder, std::vector<std::filesystem::path>& files );

	static std::wstring Key( const std::filesystem::path& file );

	std::filesystem::path m_root;
	ProductSources m_sources;
	ReadErrors& m_errors;
};
