#pragma once

// ChunkParser.h: the strict reader of the chunks of a class file or of the body
// of a package file (ChunkParser.cpp). It accepts only the forms that the tools
// write, and reports anything else as an error with its file and line.

#include "Chunk.h"
#include "ReadErrors.h"
#include "SourceContents.h"
#include "SourceLexer.h"

#include <filesystem>
#include <map>
#include <string>
#include <tuple>
#include <vector>

class ChunkParser
{
public:
	ChunkParser( const std::filesystem::path& file, ReadErrors& errors );

	// Read the chunks into contents. The class of an attribute (guid:,
	// comment:, ...) must be defined earlier in the same chunks.
	void Parse( const std::vector<Chunk>& chunks, SourceContents& contents );

private:
	using MethodKey = std::tuple<std::string, bool, std::string>;
	// The white space that the image skips before each chunk
	static constexpr const char* Separators = " \t\r\n\f";


	void ParseExpression( const Chunk& chunk, SourceContents& contents );
	void ParseDefinition( SourceLexer& lexer, const std::string& superclassName, const std::string& shapeKeyword, int line, SourceContents& contents );
	void ParseClassMessage( SourceLexer& lexer, const std::string& className, bool isMeta, const Token& keyword, SourceContents& contents );
	size_t ParseSection( const std::vector<Chunk>& chunks, size_t index, SourceContents& contents );
	size_t ParseMethods( const std::vector<Chunk>& chunks, size_t index, const std::string& className, bool isMeta, SourceContents& contents );
	size_t ParseMethodCategories( const std::vector<Chunk>& chunks, size_t index, const std::string& className, bool isMeta );
	size_t ParseClassCategories( const std::vector<Chunk>& chunks, size_t index, ClassDefinition* definition );
	void ApplyMethodCategories( SourceContents& contents );

	ClassDefinition* FindClass( SourceContents& contents, const std::string& name, int line );
	bool ParseSymbolArray( SourceLexer& lexer, std::vector<std::string>& symbols, int line );
	bool Expect( SourceLexer& lexer, TokenKind kind, const std::string& text, int line );
	bool ExpectEnd( SourceLexer& lexer, int line );
	void Error( int line, const std::string& message );

	static std::vector<std::string> SplitNames( const std::string& names );
	static bool IsBlank( const std::string& text );
	// The text without the white space at its start
	static std::string TrimLeft( const std::string& text );

	const std::filesystem::path& m_file;
	ReadErrors& m_errors;
	std::map<MethodKey, std::vector<std::string>> m_methodCategories;
	std::map<MethodKey, int> m_categoryLines;
};
