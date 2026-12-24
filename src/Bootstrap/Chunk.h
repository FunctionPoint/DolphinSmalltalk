#pragma once

// Chunk.h: one chunk of a file in chunk format, as ChunkFile splits it: the text
// up to the next "!", with each "!!" read as one "!"

#include <string>

struct Chunk
{
	std::string text;
	// The line on which the chunk starts, counted from 1
	int line;
};
