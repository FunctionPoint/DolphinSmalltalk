#pragma once

// Token.h: a token of Smalltalk source, as SourceLexer reads it

#include <string>

enum class TokenKind
{
	End,
	// foo, Foo
	Identifier,
	// foo:
	Keyword,
	// #foo, #foo:bar:, #+ or #'foo bar'; the text is the symbol, without # and
	// quotes
	Symbol,
	// 'it''s'; the text is the string, without quotes and with '' read as '
	String,
	// 16rFF, -1, 1.5e3; the text is the source
	Number,
	// $a; the text is the source after the $
	Character,
	// #(
	LiteralArray,
	// #[
	ByteArray,
	// :=
	Assignment,
	// ->, +, ,
	BinarySelector,
	// ( ) . ; | [ ] { } ^
	Punctuation,
	// a character that starts no token
	Invalid
};

struct Token
{
	TokenKind kind;
	std::string text;
	int line;
};
