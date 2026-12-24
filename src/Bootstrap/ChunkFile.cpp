// ChunkFile.cpp: reading a source file and splitting text in chunk format
// (ChunkFile.h)

#include "pch.h"
#include "Ist.h"
#include "ChunkFile.h"

bool ChunkFile::ReadText( const std::filesystem::path& root, const std::filesystem::path& file, ReadErrors& errors, std::string& text )
{
	std::ifstream stream( root / file, std::ios::binary );
	if( !stream ) {
		errors.Add( file, 0, "can't be read" );
		return false;
	}
	std::ostringstream contents;
	contents << stream.rdbuf();
	text = contents.str();
	if( text.starts_with( "\xEF\xBB\xBF" ) )
		text.erase( 0, 3 );
	return true;
}

std::vector<Chunk> ChunkFile::Split( std::string_view text, int firstLine, const std::filesystem::path& file, ReadErrors& errors )
{
	std::vector<Chunk> chunks;
	std::string current;
	int line = firstLine;
	int start = firstLine;
	for( size_t i = 0; i < text.size(); i++ ) {
		char ch = text[ i ];
		if( ch == '!' ) {
			if( i + 1 < text.size() && text[ i + 1 ] == '!' ) {
				current += '!';
				i++;
				continue;
			}
			chunks.push_back( Chunk { std::move( current ), start } );
			current.clear();
			start = line;
			continue;
		}
		if( ch == '\n' )
			line++;
		current += ch;
	}
	if( current.find_first_not_of( " \t\r\n" ) != std::string::npos )
		errors.Add( file, start, "text after the last chunk" );
	return chunks;
}
