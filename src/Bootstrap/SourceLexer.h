#pragma once

// SourceLexer.h: reading the tokens of Smalltalk source, for the fixed forms of
// the class files, package files and pool files (SourceLexer.cpp)

#include "Token.h"

#include <optional>
#include <string>
#include <string_view>

class SourceLexer
{
public:
	SourceLexer( std::string_view source, int firstLine );

	// The next token, after white space and comments. Once the source is used
	// up, every token is End.
	Token Next();

	// The next token, which the next Next answers too
	const Token& Peek();

	// The source after the last token that Next answered, which must not have
	// been peeked at
	std::string_view Remainder() const;

	// The selector of a method, from the start of its source: a unary, binary
	// or keyword selector. Empty if the source doesn't start with one.
	static std::string MethodSelector( std::string_view source );

private:
	static bool IsLetter( char ch );
	static bool IsDigit( char ch );
	static bool IsBinaryCharacter( char ch );

	void SkipSeparators();
	Token Read();
	Token ReadNumber();
	Token ReadString();
	Token ReadSymbol();

	std::string_view m_source;
	size_t m_position;
	int m_line;
	std::optional<Token> m_peeked;
};
