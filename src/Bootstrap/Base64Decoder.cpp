// Base64Decoder.cpp: decoding base 64 text (Base64Decoder.h)

#include "pch.h"
#include "Ist.h"
#include "Base64Decoder.h"

bool Base64Decoder::Decode( std::string_view text, std::vector<std::uint8_t>& bytes )
{
	bytes.clear();
	if( text.size() % 4 != 0 )
		return false;
	size_t padding = 0;
	if( !text.empty() && text.back() == '=' )
		padding = text.size() >= 2 && text[text.size() - 2] == '=' ? 2 : 1;
	bytes.reserve( text.size() / 4 * 3 );
	for( size_t i = 0; i < text.size(); i += 4 ) {
		bool isLast = i + 4 == text.size();
		size_t count = isLast ? 4 - padding : 4;
		std::uint32_t group = 0;
		for( size_t j = 0; j < 4; j++ ) {
			int value = j < count ? ValueOf( text[i + j] ) : 0;
			if( value < 0 )
				return false;
			group = group << 6 | static_cast<std::uint32_t>( value );
		}
		bytes.push_back( static_cast<std::uint8_t>( group >> 16 ) );
		if( count > 2 )
			bytes.push_back( static_cast<std::uint8_t>( group >> 8 ) );
		if( count > 3 )
			bytes.push_back( static_cast<std::uint8_t>( group ) );
	}
	return true;
}

int Base64Decoder::ValueOf( char ch )
{
	if( ch >= 'A' && ch <= 'Z' )
		return ch - 'A';
	if( ch >= 'a' && ch <= 'z' )
		return ch - 'a' + 26;
	if( ch >= '0' && ch <= '9' )
		return ch - '0' + 52;
	if( ch == '+' )
		return 62;
	if( ch == '/' )
		return 63;
	return -1;
}
