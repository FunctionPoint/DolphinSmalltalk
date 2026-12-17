// Lexer.cpp: class Lexer (Lexer.h), which splits Smalltalk source text into
// tokens.

#include "pch.h"
#include "Environment.h"
#include "VmApi.h"
#include "Lexer.h"
#include "CompilerApi.h"

static const uint8_t commentDelimiter = '"';
static const uint8_t stringDelimiter = '\'';
static const uint8_t charLiteralPrefix = '$';
static const uint8_t literalPrefix = '#';

///////////////////////

Lexer::Lexer()
{
	m_base = textpos_t::start;
	m_buffer = ( LPUTF8 ) "";
	m_cc = '\0';
	m_cp = nullptr;
	m_integer = 0;
	m_lastTokenRange = TextRange( textpos_t::start, textpos_t::start );
	m_lineno = 0;
	m_thisTokenRange = TextRange( textpos_t::start, textpos_t::start );
	m_token = nullptr;
	m_tokenType = LexToken::None;
	m_tp = nullptr;
	m_locale = _create_locale( LC_ALL, "C" );
}

Lexer::~Lexer()
{
	_free_locale( m_locale );
	delete[] m_token;
}

void Lexer::CompileError( LexError error, Oop extra )
{
	CompileError( ThisTokenRange(), error, extra );
}

void Lexer::CompileError( ParseError error, Oop extra )
{
	CompileError( ThisTokenRange(), error, extra );
}

void Lexer::CompileError( const TextRange& range, LexError error, Oop extra )
{
	ReportError( static_cast<int>( error ), range, std::span<const Oop>( &extra, extra != 0 ? 1 : 0 ) );
}

void Lexer::CompileError( const TextRange& range, ParseError error, Oop extra )
{
	ReportError( static_cast<int>( error ), range, std::span<const Oop>( &extra, extra != 0 ? 1 : 0 ) );
}

void Lexer::SetText( const char8_t* compiletext, textpos_t offset )
{
	m_tokenType = LexToken::None;
	m_buffer = compiletext;
	m_cp = m_buffer.c_str();
	m_token = new char8_t[ m_buffer.size() + 1 ];
	m_lineno = 1;
	m_base = offset;
	AdvanceCharPtr( static_cast<size_t>( offset ) );
}

bool Lexer::ThisTokenIsBinary( const char match ) const
{
	return m_tokenType == LexToken::Binary && m_token[ 0 ] == match && m_token[ 1 ] == 0;
}

bool Lexer::ThisTokenIsSpecial( const char match ) const
{
	return m_tokenType == LexToken::Special && m_token[ 0 ] == match && m_token[ 1 ] == 0;
}

char8_t Lexer::NextChar()
{
	m_cc = *m_cp ? *m_cp++ : '\0';
	if( m_cc == '\n' )
		m_lineno++;
	return m_cc;
}

char8_t Lexer::Step()
{
	char8_t ch = NextChar();
	if( ch ) {
		*m_tp++ = ch;
		*m_tp = 0;
		++m_thisTokenRange.m_stop;
	}
	return ch;
}

char8_t Lexer::PeekAtChar( size_t lookAhead ) const
{
	return m_cp[ lookAhead ];
}

void Lexer::PushBack( char8_t ch )
{
	_ASSERTE( m_cp > m_buffer.c_str() );
	if( ch ) {
		--m_cp;
		_ASSERTE( *m_cp == ch );
		m_cc = ch;
		if( m_cc == '\n' ) {
			_ASSERTE( m_lineno > 1 );
			m_lineno--;
		}
	}
}

// N.B. This routine assumes it is not stepping back over line ends
void Lexer::StepBack( size_t n )
{
	m_cp -= n;
	m_cc = *m_cp;
	m_thisTokenRange.m_stop -= n;
	m_token[ m_thisTokenRange.Span() ] = 0;
}

LexToken Lexer::ThisToken() const
{
	return m_tokenType;
}

void Lexer::SetThisToken( LexToken tok )
{
	m_tokenType = tok;
}

bool Lexer::AtEnd() const
{
	return m_tokenType == LexToken::Eof;
}

LPUTF8 Lexer::ThisTokenText() const
{
	return m_token;
}

int32_t Lexer::ThisTokenInteger() const
{
	return m_integer;
}

bool Lexer::ThisTokenIsClosing() const
{
	return m_tokenType >= LexToken::CloseParen && m_tokenType <= LexToken::Eof;
}

bool Lexer::ThisTokenIsAssignment() const
{
	return m_tokenType == LexToken::Assignment;
}

bool Lexer::ThisTokenIsReturn() const
{
	return m_tokenType == LexToken::Return;
}

bool Lexer::ThisTokenIsNumber() const
{
	return m_tokenType >= LexToken::SmallIntegerConst && m_tokenType <= LexToken::ScaledDecimalConst;
}

std::u8string Lexer::GetTextRange( const TextRange& r )
{
	return m_buffer.substr( static_cast<size_t>( r.m_start ), r.Span() );
}

void Lexer::AdvanceCharPtr( size_t offset )
{
	m_cp += offset;
}

TextRange Lexer::CompileTextRange() const
{
	return TextRange( textpos_t::start, EndOfText() );
}

LPUTF8 Lexer::Text() const
{
	return m_buffer.c_str();
}

textpos_t Lexer::TextOffset() const
{
	return m_base;
}

size_t Lexer::ParsedLength() const
{
	return m_cp - Text() - static_cast<size_t>( TextOffset() );
}

const TextRange& Lexer::ThisTokenRange() const
{
	return m_thisTokenRange;
}

const TextRange& Lexer::LastTokenRange() const
{
	return m_lastTokenRange;
}

textpos_t Lexer::ErrorPosition() const
{
	return AtEnd() ? ThisTokenRange().m_stop : LastTokenRange().m_stop;
}

size_t Lexer::TextLength() const
{
	return m_buffer.size();
}

textpos_t Lexer::EndOfText() const
{
	return static_cast<textpos_t>( m_buffer.size() - 1 );
}

const char8_t* Lexer::CharPtr() const
{
	return m_cp;
}

int Lexer::LineNo() const
{
	return m_lineno;
}

textpos_t Lexer::CharPosition() const
{
	return static_cast<textpos_t>( ( m_cp - m_buffer.c_str() ) - 1 );
}

//******************************************************************************
// ANSI X3J20 Compliant Lexicon (added by BSM)
//
// N.B. These must not be internationalized (currently)
//******************************************************************************

bool Lexer::IsNonCaseLetter( char8_t c )
{
	return c == '_';
}

bool Lexer::IsUpper( char8_t c )
{
	return c >= 'A' && c <= 'Z';
}

bool Lexer::IsLower( char8_t c )
{
	return c >= 'a' && c <= 'z';
}

bool Lexer::IsLetter( char8_t c )
{
	return IsLower( c ) || IsUpper( c ) || IsNonCaseLetter( c );
}

bool Lexer::IsDigit( char8_t c )
{
	return c >= '0' && c <= '9';
}

bool Lexer::IsIdentifierFirst( char8_t c )
{
	return IsLetter( c );
}

bool Lexer::IsIdentifierSubsequent( char8_t c )
{
	return IsLetter( c ) || IsDigit( c );
}

bool Lexer::IsSpace( char8_t c )
{
	return c == 0x20 || ( c >= 0x09 && c <= 0x0D );
}

// ANSI Binary chars are ...
// Note that this does include '-', and therefore whitespace is
// required to separate negation from a binary operator
bool Lexer::IsAnsiBinaryChar( char8_t ch )
{
	switch( ch ) {
	case '!':
	case '%':
	case '&':
	case '*':
	case '+':
	case ',':
	case '/':
	case '<':
	case '=':
	case '>':
	case '?':
	case '@':
	case '\\':
	case '~':
	case '|':
	case '-':
		return true;
	}
	return false;
}

bool Lexer::IsASingleBinaryChar( char8_t ch ) const
{
	// Returns true if (ch) is a single binary characater
	// that can't be continued.
	//
	switch( ch ) {
	case '[':
	case '(':
	case '{':
	case '#':
		return true;
	}
	return false;
}

inline void Lexer::SkipBlanks()
{
	// Skips blanks in the input stream but emits syntax colouring for newlines
	uint8_t ch = m_cc;
	while( ch && IsSpace( ch ) )
		ch = NextChar();
}

void Lexer::SkipComments()
{
	textpos_t commentStart = CharPosition();
	while( m_cc == commentDelimiter ) {
		uint8_t ch;
		do {
			ch = NextChar();
		} while( ch && ch != commentDelimiter );

		if( !ch ) {
			// Break out at EOF
			CompileError( TextRange( commentStart, CharPosition() ), LexError::CommentNotClosed );
		}

		const char8_t* ep = m_cp;
		NextChar();
		SkipBlanks();
	}
}

inline bool IsSign( char8_t ch )
{
	return ch == '-' || ch == '+';
}

double Lexer::ThisTokenFloat() const
{
	_CRT_DOUBLE result;
	int retval = _atodbl_l( &result, (LPSTR) m_token, m_locale );
	if( retval != 0 ) {
		// Most likely overflow or underflow. _atodbl will have set an appropriate continuation value
		const_cast<Lexer*>( this )->CompileError( LexError::BadNumber );
	}

	return result.x;
}

void Lexer::ScanFloat()
{
	uint8_t ch = NextChar();
	if( IsDigit( PeekAtChar() ) ) {
		m_tokenType = LexToken::FloatingConst;

		do {
			*m_tp++ = ch;
			ch = NextChar();
		} while( IsDigit( ch ) );

		// Read the exponent, if any
		if( ch == 'e' || ch == 'd' || ch == 'q' ) {
			uint8_t peek = PeekAtChar();
			if( IsDigit( peek ) || IsSign( peek ) ) {
				if( IsSign( peek ) ) {
					NextChar();
					if( !IsDigit( PeekAtChar() ) ) {
						PushBack( peek );
						PushBack( ch );
						return;
					}

					ch = peek;
				} else
					ch = NextChar();

				*m_tp++ = 'e';

				do {
					*m_tp++ = ch;
					ch = NextChar();
				} while( IsDigit( ch ) );
			}
		}
	}

	PushBack( ch );
}

int Lexer::DigitValue( char8_t ch ) const
{
	return ch >= '0' && ch <= '9'
			   ? ch - '0'
		   : ( ch >= 'A' && ch <= 'Z' )
			   ? ch - 'A' + 10
			   : -1;
}

// Note that the first digit has already been placed in the token buffer
void Lexer::ScanInteger( Radix radix )
{
	m_integer = 0;
	m_tokenType = LexToken::SmallIntegerConst;
	int digit = DigitValue( PeekAtChar() );

	// A SmallIntegerConst is at most 32 bits; a larger literal is left to Smalltalk
	const int32_t maxval = INT32_MAX / static_cast<int32_t>( radix );

	while( digit >= 0 && digit < static_cast<int>( radix ) ) {
		*m_tp++ = NextChar();

		if( m_tokenType == LexToken::SmallIntegerConst ) {
			if( m_integer < maxval || ( m_integer == maxval && digit <= INT32_MAX % static_cast<int32_t>( radix ) ) ) {
				// we won't overflow, go ahead
				m_integer = ( m_integer * static_cast<int>( radix ) ) + digit;
			} else
				// It will have to be left to Smalltalk to calc the large integer value
				m_tokenType = LexToken::LargeIntegerConst;
		}

		digit = DigitValue( PeekAtChar() );
	}
}

// Note that the first digit has already been placed in the token buffer
void Lexer::ScanExponentInteger()
{
	char8_t e = NextChar();
	char8_t* mark = m_tp;
	*m_tp++ = e;

	char8_t ch = PeekAtChar();
	if( ch == '-' || ch == '+' ) {
		*m_tp++ = NextChar();
		ch = PeekAtChar();
	}

	if( IsDigit( ch ) ) {
		do {
			*m_tp++ = NextChar();
		} while( IsDigit( PeekAtChar() ) );
		m_tokenType = LexToken::LargeIntegerConst;
	} else {
		while( m_tp > mark ) {
			m_tp--;
			PushBack( *m_tp );
		}
	}
}

void Lexer::ScanNumber()
{
	PushBack( *--m_tp );

	ScanInteger( Radix::Decimal );

	uint8_t ch = PeekAtChar();

	// If they both read the same number of characters or the integer ended
	// in a radix specifier then we got ourselves an integer but we'll need
	// to check its in range later.
	//
	switch( ch ) {
	case 'r': {
		if( m_tokenType != LexToken::SmallIntegerConst )
			return;

		if( m_integer >= static_cast<int>( Radix::Min ) && m_integer <= static_cast<int>( Radix::Max ) ) {
			// Probably a short or long integer with a leading radix.

			*m_tp++ = NextChar();
			char8_t* startSuffix = m_tp;
			int32_t radixCandidate = m_integer;
			Radix radix = static_cast<Radix>( radixCandidate );
			ScanInteger( radix );
			if( m_tp == startSuffix ) {
				m_integer = radixCandidate;
				m_tp--;
				PushBack( ch );
			}
		}
	} break;

	case 's':
		// A ScaledDecimal
		*m_tp++ = NextChar();

		// We must read over the trailing scale (optional)
		while( IsDigit( PeekAtChar() ) )
			*m_tp++ = NextChar();

		m_tokenType = LexToken::ScaledDecimalConst;
		break;

	case '.':
		// Its probably a floating value but might actually
		// be the end of statement
		ScanFloat();

		if( PeekAtChar() == 's' ) {
			// Its a scaled decimal - include any trailing digits
			*m_tp++ = NextChar();

			while( IsDigit( PeekAtChar() ) )
				*m_tp++ = NextChar();

			m_tokenType = LexToken::ScaledDecimalConst;
		}
		break;

	case 'e': {
		// Allow old St-80 exponent form, such as 1e6
		ScanExponentInteger();
	}

	default:
		break;
	};
}

// Read string up to terminating quote, ignoring embedded double quotes
LexToken Lexer::ScanString( textpos_t stringStart )
{
	uint8_t ch;
	bool isAscii = true;
	do {
		ch = NextChar();
		if( !ch ) {
			CompileError( TextRange( stringStart, CharPosition() ), LexError::StringNotClosed );
		} else {
			if( ch == stringDelimiter ) {
				// Possible termination or double quotes
				if( PeekAtChar() == stringDelimiter )
					ch = NextChar();
				else
					break;
			} else if( ch > 127 )
				isAscii = false;

			*m_tp++ = ch;
		}
	} while( ch );

	return isAscii ? LexToken::AnsiStringConst : LexToken::Utf8StringConst;
}

void Lexer::ScanName()
{
	while( IsIdentifierSubsequent( NextChar() ) )
		*m_tp++ = m_cc;
	*m_tp = 0;
	LPUTF8 tok = ThisTokenText();
	if( !strcmp( (LPCSTR) tok, "true" ) )
		m_tokenType = LexToken::TrueConst;
	else if( !strcmp( (LPCSTR) tok, "false" ) )
		m_tokenType = LexToken::FalseConst;
	else if( !strcmp( (LPCSTR) tok, "nil" ) )
		m_tokenType = LexToken::NilConst;
}

void Lexer::ScanQualifiedName()
{
	LPUTF8 endLastWord = m_tp;
	*m_tp++ = m_cc;
	ScanName();
	if( m_tokenType != LexToken::NameConst )
		m_tokenType = LexToken::NameConst;
	else if( m_cc == '.' && IsLetter( PeekAtChar() ) )
		ScanQualifiedName();
	else
		PushBack( m_cc );
}

void Lexer::ScanIdentifierOrKeyword()
{
	m_tokenType = LexToken::NameConst;
	ScanName();
	if( m_tokenType == LexToken::NameConst && m_cc == '.' && IsLetter( PeekAtChar() ) )
		ScanQualifiedName();
	else {
		// It might be a Keyword terminated with a ':' (but not :=)
		// in which case we need to include it.
		if( m_cc == ':' && PeekAtChar() != '=' ) {
			*m_tp++ = m_cc;
			m_tokenType = LexToken::NameColon;
		} else {
			PushBack( m_cc );
		}
	}
}

void Lexer::ScanSymbol()
{
	char8_t* lastColon = nullptr;
	while( IsIdentifierFirst( m_cc ) ) {
		*m_tp++ = m_cc;
		NextChar();
		while( IsIdentifierSubsequent( m_cc ) ) {
			*m_tp++ = m_cc;
			NextChar();
		}
		if( m_cc == ':' ) {
			lastColon = m_tp;
			*m_tp++ = m_cc;
			NextChar();
		}
	}

	if( lastColon != nullptr && *( m_tp - 1 ) != ':' ) {
		m_cp = m_cp - ( m_tp - lastColon );
		m_tp = lastColon + 1;
		NextChar();
	} else
		PushBack( m_cc );
}

void Lexer::ScanBinary()
{
	while( IsAnsiBinaryChar( m_cc ) ) {
		*m_tp++ = m_cc;
		NextChar();
	}
	PushBack( m_cc );
}

void Lexer::ScanLiteral()
{
	// Literal; remove #
	m_tp--;
	NextChar();

	if( IsIdentifierFirst( m_cc ) ) {
		ScanSymbol();
		m_tokenType = LexToken::SymbolConst;
	}

	else if( IsAnsiBinaryChar( m_cc ) ) {
		ScanBinary();
		m_tokenType = LexToken::SymbolConst;
	}

	else if( m_cc == stringDelimiter ) {
		// Quoted Symbol
		ScanString( CharPosition() );
		m_tokenType = LexToken::SymbolConst;
	}

	else if( m_cc == '(' ) {
		m_tokenType = LexToken::ArrayBegin;
	}

	else if( m_cc == '[' ) {
		m_tokenType = LexToken::ByteArrayBegin;
	}

	else if( m_cc == literalPrefix ) {
		// Second hash, so should be a constant expression ##(xxx)
		NextChar();
		if( m_cc != '(' )
			CompileError( TextRange( CharPosition(), CharPosition() ), LexError::ExpectExtendedLiteral );
		m_tokenType = LexToken::ExprConstBegin;
	}

	else {
		m_thisTokenRange.m_stop = CharPosition();
		CompileError( LexError::ExpectConst );
	}
}

LexToken Lexer::NextToken()
{
	m_lastTokenRange = m_thisTokenRange;
	NextChar();

	// Skip blanks and comments
	SkipBlanks();
	SkipComments();

	// Start remembering this token
	textpos_t start = CharPosition();
	m_thisTokenRange.m_start = start;

	m_tp = m_token;
	uint8_t ch = m_cc;

	*m_tp++ = ch;

	if( !ch ) {
		// Hit EOF straightaway - so be careful not to write another Null term into the token
		// as this would involve writing off the end of the token buffer
		m_tokenType = LexToken::Eof;
		m_thisTokenRange.m_stop = start;
		m_thisTokenRange.m_start = start + 1;
	} else {
		if( IsIdentifierFirst( ch ) ) {
			ScanIdentifierOrKeyword();
		}

		else if( IsDigit( ch ) ) {
			ScanNumber();
		}

		else if( ch == '-' && IsDigit( PeekAtChar() ) ) {
			Step();
			ScanNumber();
			if( m_tokenType == LexToken::SmallIntegerConst )
				m_integer *= -1;
		} else if( ch == literalPrefix ) {
			ScanLiteral();
		}

		else if( ch == stringDelimiter ) {
			textpos_t stringStart = CharPosition();
			// String constant; remove quote
			m_tp--;
			m_tokenType = ScanString( stringStart );
		}

		else if( ch == charLiteralPrefix ) {
			ScanLiteralCharacter();
		}

		else if( ch == '^' ) {
			m_tokenType = LexToken::Return;
		}

		else if( ch == ':' ) {
			if( PeekAtChar() == '=' ) {
				m_tokenType = LexToken::Assignment;
				*m_tp++ = NextChar();
			} else
				m_tokenType = LexToken::Special;
		}

		else if( ch == ')' ) {
			m_tokenType = LexToken::CloseParen;
		}

		else if( ch == '.' ) {
			m_tokenType = LexToken::CloseStatement;
		}

		else if( ch == ']' ) {
			m_tokenType = LexToken::CloseSquare;
		}

		else if( ch == '}' ) {
			m_tokenType = LexToken::CloseBrace;
		}

		else if( ch == ';' ) {
			m_tokenType = LexToken::Cascade;
		}

		else if( IsASingleBinaryChar( ch ) ) {
			// Single binary expressions
			m_tokenType = LexToken::Binary;
		}

		else if( IsAnsiBinaryChar( ch ) ) {
			m_tokenType = LexToken::Binary;
		} else {
			textpos_t pos = CharPosition();
			int32_t cp = ReadUtf8( ch );
			CompileError( TextRange( pos, pos ), LexError::BadChar, ToOop( VmApi::NewCharacter( cp < 0 ? 0xFFFD : cp ) ) );
		}

		*m_tp = '\0';
	}

	m_thisTokenRange.m_stop = CharPosition();
	return m_tokenType;
}

int32_t Lexer::ReadUtf8()
{
	uint8_t ch = Step();
	return ReadUtf8( ch );
}

int32_t Lexer::ReadUtf8( char8_t ch )
{
	if( __isascii( ch ) ) {
		return ch;
	} else {
		uint32_t codePoint = -1;

		if( ch >= 0xc0 ) {
			uint8_t ch2 = Step();
			if( ( ch2 & 0xC0 ) != 0x80 )
				return -1;
			codePoint = ( ch & 0x1F ) << 6 | ( ch2 & 0x3F );

			if( ch >= 0xE0 ) {
				uint8_t ch3 = Step();
				if( ( ch3 & 0xC0 ) != 0x80 )
					return -1;
				codePoint = ( codePoint & 0x3FF ) << 6 | ( ch3 & 0x3F );

				if( ch >= 0xF0 ) {
					uint8_t ch4 = Step();
					if( ( ch4 & 0xC0 ) != 0x80 )
						return -1;
					codePoint = ( codePoint & 0x7FFF ) << 6 | ( ch4 & 0x3F );
				}
			}
		}
		return codePoint;
	}
}

void Lexer::ScanLiteralCharacter()
{
	m_tokenType = LexToken::CharConst;
	m_integer = 0;

	// This is one of the few places we need to be aware of UTF-8 encoding. Generally the only chars that are significant to the compiler are
	// ascii. This would change if we decided to allow multi-lingual characters in identifiers, for example. But at present we parse only
	// the ANSI X3J20 lexicon, which only recognises English letters, digits, and some ascii symbols and whitespace characters. That doesn't
	// prevent the compiler successfully reading multi-lingual characters in literal strings, as they are opaque to the compiler.
	int32_t codePoint = ReadUtf8();

	if( codePoint == 0 ) {
		// Reached EOF
		textpos_t pos = CharPosition();
		m_thisTokenRange.m_stop = pos;
		CompileError( LexError::ExpectChar );
		return;
	} else if( codePoint == '\\' ) {
		// Dolphin supports an extended C-style escaped character syntax (used in many languages)
		switch( PeekAtChar() ) {
		case '0':
			Step();
			m_integer = '\0';
			return;
		case 'a':
			Step();
			m_integer = '\a';
			return;
		case 'b':
			Step();
			m_integer = '\b';
			return;
		case 'f':
			Step();
			m_integer = '\f';
			return;
		case 'n':
			Step();
			m_integer = '\n';
			return;
		case 'r':
			Step();
			m_integer = '\r';
			return;
		case 't':
			Step();
			m_integer = '\t';
			return;
		case 'v':
			Step();
			m_integer = '\v';
			return;
		case 'x':
			Step();
			codePoint = ReadHexCodePoint();
			if( codePoint < 0 ) {
				textpos_t pos = CharPosition();
				m_thisTokenRange.m_stop = pos;
				CompileError( LexError::ExpectCodePoint );
				return;
			}
			break;
		default:
			break;
		}
	}

	if( static_cast<char32_t>( codePoint ) > MaxCodePoint || U_IS_UNICODE_NONCHAR( codePoint ) ) {
		textpos_t pos = CharPosition();
		m_thisTokenRange.m_stop = pos;
		CompileError( LexError::BadCodePoint );
	} else {
		m_integer = codePoint;
	}
}

inline int32_t Lexer::ReadHexCodePoint()
{
	int digit = DigitValue( PeekAtChar() );
	if( digit < 0 || digit >= 16 ) {
		Step();
		return -1;
	}

	int32_t codePoint = 0;

	do {
		Step();

		// Avoid potential overflow for long hex sequence
		if( codePoint <= MaxCodePoint )
			codePoint = ( codePoint * 16 ) + digit;

		digit = DigitValue( PeekAtChar() );
	} while( digit >= 0 && digit < 16 );

	return codePoint;
}
