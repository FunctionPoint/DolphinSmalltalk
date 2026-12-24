#pragma once

// ChunkFile.h: reading a source file and splitting text in chunk format
// (ChunkFile.cpp)

#include "Chunk.h"
#include "ReadErrors.h"

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

class ChunkFile
{
public:
	// Read a UTF-8 file, without its byte order mark if it has one, into text.
	// Answers false, with an error, if the file can't be read.
	static bool ReadText( const std::filesystem::path& root, const std::filesystem::path& file, ReadErrors& errors, std::string& text );

	// Split text in chunk format: each chunk ends with a "!", and "!!" stands
	// for one "!". Only white space may follow the last chunk.
	static std::vector<Chunk> Split( std::string_view text, int firstLine, const std::filesystem::path& file, ReadErrors& errors );
};
