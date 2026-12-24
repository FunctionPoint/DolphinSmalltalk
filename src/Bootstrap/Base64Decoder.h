#pragma once

// Base64Decoder.h: decoding the base 64 text of binary values in the sources
// (Base64Decoder.cpp)

#include <cstdint>
#include <string_view>
#include <vector>

class Base64Decoder
{
public:
	// Decode text in the standard alphabet, with its padding. Answers false if
	// the text isn't valid base 64.
	static bool Decode( std::string_view text, std::vector<std::uint8_t>& bytes );

private:
	// The value of a character of the alphabet, or -1
	static int ValueOf( char ch );
};
