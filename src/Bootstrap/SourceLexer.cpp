// SourceLexer.cpp: reading the tokens of Smalltalk source (SourceLexer.h)

#include "pch.h"
#include "Ist.h"
#include "SourceLexer.h"

bool SourceLexer::IsLetter( char ch )
{
	return ( ch >= 'a' && ch <= 'z' ) || ( ch >= 'A' && ch <= 'Z' ) || ch == '_';
}

bool SourceLexer::IsDigit( char ch )
{
	return ch >= '0' && ch <= '9';
}

bool SourceLexer::IsBinaryCharacter( char ch )
{
	return std::string_view( "+-*/\\<>=~@%&?,|" ).find( ch ) != std::string_view::npos;
}

SourceLexer::SourceLexer( std::string_view source, int firstLine ) :
	m_source( source ),
	m_position( 0 ),
	m_line( firstLine )
{
}

Token SourceLexer::Next()
{
	if( m_peeked ) {
		Token token = std::move( *m_peeked );
		m_peeked.reset();
		return token;
	}
	return Read();
}

const Token& SourceLexer::Peek()
{
	if( !m_peeked )
		m_peeked = Read();
	return *m_peeked;
}

std::string_view SourceLexer::Remainder() const
{
	assert( !m_peeked );
	return m_source.substr( m_position );
}

void SourceLexer::SkipSeparators()
{
	while( m_position < m_source.size() ) {
		char ch = m_source[ m_position ];
		if( ch == '\n' ) {
			m_line++;
			m_position++;
		}
		else if( ch == ' ' || ch == '\t' || ch == '\r' || ch == '\f' )
			m_position++;
		else if( ch == '"' ) {
			// A comment, which may span lines
			m_position++;
			while( m_position < m_source.size() && m_source[ m_position ] != '"' ) {
				if( m_source[ m_position ] == '\n' )
					m_line++;
				m_position++;
			}
			m_position++;
		}
		else
			break;
	}
}

Token SourceLexer::Read()
{
	SkipSeparators();
	if( m_position >= m_source.size() )
		return Token { TokenKind::End, "", m_line };

	char ch = m_source[ m_position ];
	if( IsLetter( ch ) ) {
		size_t start = m_position;
		while( m_position < m_source.size() && ( IsLetter( m_source[ m_position ] ) || IsDigit( m_source[ m_position ] ) ) )
			m_position++;
		if( m_position < m_source.size() && m_source[ m_position ] == ':' && ( m_position + 1 >= m_source.size() || m_source[ m_position + 1 ] != '=' ) ) {
			m_position++;
			return Token { TokenKind::Keyword, std::string( m_source.substr( start, m_position - start ) ), m_line };
		}
		return Token { TokenKind::Identifier, std::string( m_source.substr( start, m_position - start ) ), m_line };
	}
	if( IsDigit( ch ) || ( ch == '-' && m_position + 1 < m_source.size() && IsDigit( m_source[ m_position + 1 ] ) ) )
		return ReadNumber();
	if( ch == '\'' )
		return ReadString();
	if( ch == '#' )
		return ReadSymbol();
	if( ch == '$' && m_position + 1 < m_source.size() ) {
		// One character, which may take several bytes in UTF-8
		size_t start = ++m_position;
		m_position++;
		while( m_position < m_source.size() && ( static_cast<unsigned char>( m_source[ m_position ] ) & 0xC0 ) == 0x80 )
			m_position++;
		return Token { TokenKind::Character, std::string( m_source.substr( start, m_position - start ) ), m_line };
	}
	if( ch == ':' && m_position + 1 < m_source.size() && m_source[ m_position + 1 ] == '=' ) {
		m_position += 2;
		return Token { TokenKind::Assignment, ":=", m_line };
	}
	if( std::string_view( "().;[]{}^" ).find( ch ) != std::string_view::npos ) {
		m_position++;
		return Token { TokenKind::Punctuation, std::string( 1, ch ), m_line };
	}
	if( ch == '|' ) {
		m_position++;
		return Token { TokenKind::Punctuation, "|", m_line };
	}
	if( IsBinaryCharacter( ch ) ) {
		size_t start = m_position;
		while( m_position < m_source.size() && IsBinaryCharacter( m_source[ m_position ] ) )
			m_position++;
		return Token { TokenKind::BinarySelector, std::string( m_source.substr( start, m_position - start ) ), m_line };
	}
	m_position++;
	return Token { TokenKind::Invalid, std::string( 1, ch ), m_line };
}

Token SourceLexer::ReadNumber()
{
	// [-]digits, then optionally a radix (16rFF), a fraction (.5) and an
	// exponent (e-3)
	size_t start = m_position;
	if( m_source[ m_position ] == '-' )
		m_position++;
	auto digits = [ this ]( bool letters ) {
		while( m_position < m_source.size() && ( IsDigit( m_source[ m_position ] ) || ( letters && m_source[ m_position ] >= 'A' && m_source[ m_position ] <= 'Z' ) ) )
			m_position++;
	};
	digits( false );
	bool radix = m_position < m_source.size() && m_source[ m_position ] == 'r';
	if( radix ) {
		m_position++;
		digits( true );
	}
	if( m_position + 1 < m_source.size() && m_source[ m_position ] == '.' && IsDigit( m_source[ m_position + 1 ] ) ) {
		m_position++;
		digits( radix );
	}
	if( m_position + 1 < m_source.size() && ( m_source[ m_position ] == 'e' || m_source[ m_position ] == 'd' || m_source[ m_position ] == 'q' ) &&
		( IsDigit( m_source[ m_position + 1 ] ) || m_source[ m_position + 1 ] == '-' ) ) {
		m_position += 2;
		digits( false );
	}
	return Token { TokenKind::Number, std::string( m_source.substr( start, m_position - start ) ), m_line };
}

Token SourceLexer::ReadString()
{
	int line = m_line;
	std::string text;
	m_position++;
	for( ;; ) {
		if( m_position >= m_source.size() )
			return Token { TokenKind::Invalid, "unterminated string", line };
		char ch = m_source[ m_position++ ];
		if( ch == '\'' ) {
			if( m_position < m_source.size() && m_source[ m_position ] == '\'' ) {
				text += '\'';
				m_position++;
				continue;
			}
			return Token { TokenKind::String, std::move( text ), line };
		}
		if( ch == '\n' )
			m_line++;
		text += ch;
	}
}

Token SourceLexer::ReadSymbol()
{
	m_position++;
	if( m_position >= m_source.size() )
		return Token { TokenKind::Invalid, "#", m_line };
	char ch = m_source[ m_position ];
	if( ch == '(' ) {
		m_position++;
		return Token { TokenKind::LiteralArray, "#(", m_line };
	}
	if( ch == '[' ) {
		m_position++;
		return Token { TokenKind::ByteArray, "#[", m_line };
	}
	if( ch == '\'' ) {
		Token string = ReadString();
		if( string.kind == TokenKind::String )
			string.kind = TokenKind::Symbol;
		return string;
	}
	size_t start = m_position;
	if( IsLetter( ch ) ) {
		// Identifiers and keywords: foo, foo:, foo:bar:, and the dotted form
		// of qualified names isn't used in the sources
		while( m_position < m_source.size() && ( IsLetter( m_source[ m_position ] ) || IsDigit( m_source[ m_position ] ) || m_source[ m_position ] == ':' ) )
			m_position++;
	}
	else {
		while( m_position < m_source.size() && IsBinaryCharacter( m_source[ m_position ] ) )
			m_position++;
	}
	if( m_position == start )
		return Token { TokenKind::Invalid, "#", m_line };
	return Token { TokenKind::Symbol, std::string( m_source.substr( start, m_position - start ) ), m_line };
}

std::string SourceLexer::MethodSelector( std::string_view source )
{
	SourceLexer lexer( source, 1 );
	Token first = lexer.Next();
	if( first.kind == TokenKind::Identifier )
		return first.text;
	if( first.kind == TokenKind::BinarySelector || ( first.kind == TokenKind::Punctuation && first.text == "|" ) )
		return first.text;
	std::string selector;
	Token token = std::move( first );
	while( token.kind == TokenKind::Keyword ) {
		selector += token.text;
		if( lexer.Next().kind != TokenKind::Identifier )
			return "";
		token = lexer.Next();
	}
	return selector;
}
