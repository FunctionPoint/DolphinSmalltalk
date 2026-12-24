#pragma once

// PoolReader.h: reading the source file of a pool of constants (PoolReader.cpp)

#include "PoolDefinition.h"
#include "ReadErrors.h"

#include <filesystem>

class PoolReader
{
public:
	// Read the pool file, relative to the installation folder root. The pool
	// must have the name of the file. Answers false if there were errors.
	static bool Read( const std::filesystem::path& root, const std::filesystem::path& file, ReadErrors& errors, PoolDefinition& pool );
};
