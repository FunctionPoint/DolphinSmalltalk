#pragma once

// Lexer.h: class Lexer, the Smalltalk lexical analyser. It reads the source
// text (UTF-8) one token at a time, NextToken answering its LexToken: names,
// keywords, binary selectors, numbers in any radix, characters, strings,
// symbols and the other literals, and special characters. It keeps the current
// token's text, value and TextRange, the range of the previous token and the
// line number. Compiler derives from it and parses the tokens. Errors, the
// lexer's and the compiler's, go through CompileError to ReportError, which
// Compiler implements.

#include "CompilerApi.h"
#include "TextRange.h"

#include <span>

typedef const char8_t* LPUTF8;

// The type of a lexical token, which Lexer::NextToken answers
enum class LexToken {
	// Type for parsing
	None,
	NameConst,
	NameColon,
	SmallIntegerConst,
	LargeIntegerConst,
	FloatingConst,
	ScaledDecimalConst,
	CharConst,
	SymbolConst,
	TrueConst,
	FalseConst,
	NilConst,
	ArrayBegin,
	ByteArrayBegin,
	AnsiStringConst,
	Utf8StringConst,
	ExprConstBegin,
	Special,
	Binary,
	Return,
	Assignment,
	CloseParen,
	CloseStatement,
	CloseSquare,
	CloseBrace,
	Cascade,
	Eof
};

enum class Radix {
	Min = 2,
	Decimal = 10,
	Hex = 16,
	Max = 36
};

class Lexer
{
public:
	Lexer();
	virtual ~Lexer();

	char8_t Step();
	void PushBack( char8_t ch );
	void StepBack( size_t n );
	LexToken NextToken();
	LexToken ScanString( textpos_t );
	void ScanNumber();
	int DigitValue( char8_t ch ) const;
	void ScanInteger( Radix radix );
	void ScanFloat();
	void ScanExponentInteger();
	void ScanIdentifierOrKeyword();
	void ScanName();
	void ScanQualifiedName();
	void ScanLiteral();
	void ScanLiteralCharacter();
	void ScanSymbol();
	void ScanBinary();

	bool ThisTokenIsBinary( const char ) const;
	bool ThisTokenIsSpecial( const char ) const;

	// Report an error, with an object to describe it unless extra is 0
	void CompileError( const TextRange& range, LexError error, Oop extra = 0 );
	void CompileError( const TextRange& range, ParseError error, Oop extra = 0 );
	void CompileError( LexError error, Oop extra = 0 );
	void CompileError( ParseError error, Oop extra = 0 );

	LexToken ThisToken() const;
	void SetThisToken( LexToken tok );
	bool AtEnd() const;
	LPUTF8 ThisTokenText() const;
	int32_t ThisTokenInteger() const;
	double ThisTokenFloat() const;
	bool ThisTokenIsClosing() const;
	bool ThisTokenIsAssignment() const;
	bool ThisTokenIsReturn() const;
	bool ThisTokenIsNumber() const;

protected:
	static constexpr char32_t MaxCodePoint = MAX_UCSCHAR;

	// code is the number of a LexError or a ParseError, and extras are objects
	// that describe the error
	virtual void ReportError( int code, const TextRange& range, std::span<const Oop> extras ) = 0;

	char8_t PeekAtChar( size_t lookAhead = 0 ) const;
	bool IsASingleBinaryChar( char8_t ch ) const;

	//******************************************************************************
	// ANSI X3J20 Compliant Lexicon (added by BSM)
	//******************************************************************************
	static bool IsNonCaseLetter( char8_t ch );
	static bool IsLetter( char8_t ch );
	static bool IsIdentifierFirst( char8_t ch );
	static bool IsIdentifierSubsequent( char8_t ch );
	static bool IsAnsiBinaryChar( char8_t ch );

	static bool IsUpper( char8_t ch );
	static bool IsLower( char8_t ch );
	static bool IsDigit( char8_t ch );
	static bool IsSpace( char8_t ch );

	void SkipBlanks();
	void SkipComments();

	void SetText( const char8_t* compiletext, textpos_t offset );

	std::u8string GetTextRange( const TextRange& r );
	void AdvanceCharPtr( size_t offset );

	TextRange CompileTextRange() const;
	LPUTF8 Text() const;
	textpos_t TextOffset() const;
	size_t ParsedLength() const;
	const TextRange& ThisTokenRange() const;
	const TextRange& LastTokenRange() const;
	textpos_t ErrorPosition() const;
	size_t TextLength() const;
	textpos_t EndOfText() const;
	const char8_t* CharPtr() const;
	int LineNo() const;
	textpos_t CharPosition() const;

private:
	int32_t ReadUtf8();
	int32_t ReadUtf8( char8_t ch );
	int32_t ReadHexCodePoint();
	char8_t NextChar();

	// The current token
	LexToken m_tokenType;
	int32_t m_integer;
	char8_t* m_token;
	char8_t* m_tp;

	// Buffer state
	std::u8string m_buffer;
	const char8_t* m_cp;
	char8_t m_cc;
	int m_lineno;
	textpos_t m_base;

	TextRange m_thisTokenRange;
	TextRange m_lastTokenRange;

	_locale_t m_locale;
};
