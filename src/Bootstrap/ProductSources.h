#pragma once

// ProductSources.h: the folders from which ProductReader reads the product

#include <filesystem>
#include <vector>

// The folders whose packages make up the product, each relative to the
// installation folder or absolute, and whether to leave out the folders called
// Tests. ProductReader::Folders says which folders that means.
struct ProductSources
{
	std::vector<std::filesystem::path> folders;
	bool skipsTests = false;
};
