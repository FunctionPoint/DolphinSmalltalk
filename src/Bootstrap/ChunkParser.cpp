// ChunkParser.cpp: the strict reader of the chunks of a class file or of the
// body of a package file (ChunkParser.h)

#include "pch.h"
#include "Ist.h"
#include "ChunkParser.h"

ChunkParser::ChunkParser( const std::filesystem::path& file, ReadErrors& errors ) :
	m_file( file ),
	m_errors( errors )
{
}

void ChunkParser::Error( int line, const std::string& message )
{
	m_errors.Add( m_file, line, message );
}

bool ChunkParser::IsBlank( const std::string& text )
{
	return text.find_first_not_of( Separators ) == std::string::npos;
}

std::string ChunkParser::TrimLeft( const std::string& text )
{
	size_t start = text.find_first_not_of( Separators );
	return start == std::string::npos ? std::string() : text.substr( start );
}

std::vector<std::string> ChunkParser::SplitNames( const std::string& names )
{
	std::vector<std::string> result;
	std::istringstream stream( names );
	std::string name;
	while( stream >> name )
		result.push_back( name );
	return result;
}

void ChunkParser::Parse( const std::vector<Chunk>& chunks, SourceContents& contents )
{
	m_methodCategories.clear();
	m_categoryLines.clear();
	size_t i = 0;
	while( i < chunks.size() ) {
		if( IsBlank( chunks[ i ].text ) )
			// A chunk that starts with "!": a section
			i = ParseSection( chunks, i + 1, contents );
		else {
			ParseExpression( chunks[ i ], contents );
			i++;
		}
	}
	ApplyMethodCategories( contents );
}

ClassDefinition* ChunkParser::FindClass( SourceContents& contents, const std::string& name, int line )
{
	for( auto& each : contents.classes ) {
		if( each.name == name )
			return &each;
	}
	Error( line, "the class " + name + " isn't defined earlier in this file" );
	return nullptr;
}

bool ChunkParser::Expect( SourceLexer& lexer, TokenKind kind, const std::string& text, int line )
{
	Token token = lexer.Next();
	if( token.kind == kind && ( text.empty() || token.text == text ) )
		return true;
	Error( line, "expected " + ( text.empty() ? std::string( "another token" ) : text ) + " but found " + token.text );
	return false;
}

bool ChunkParser::ExpectEnd( SourceLexer& lexer, int line )
{
	Token token = lexer.Next();
	if( token.kind == TokenKind::End )
		return true;
	Error( line, "unexpected " + token.text );
	return false;
}

bool ChunkParser::ParseSymbolArray( SourceLexer& lexer, std::vector<std::string>& symbols, int line )
{
	if( !Expect( lexer, TokenKind::LiteralArray, "", line ) )
		return false;
	for( ;; ) {
		Token token = lexer.Next();
		if( token.kind == TokenKind::Punctuation && token.text == ")" )
			return true;
		if( token.kind != TokenKind::Symbol ) {
			Error( line, "expected a symbol but found " + token.text );
			return false;
		}
		symbols.push_back( token.text );
	}
}

void ChunkParser::ParseExpression( const Chunk& chunk, SourceContents& contents )
{
	SourceLexer lexer( chunk.text, chunk.line );
	Token receiver = lexer.Next();
	// A chunk that holds only a comment, such as "Class Definitions"
	if( receiver.kind == TokenKind::End )
		return;
	int line = receiver.line;
	if( receiver.kind != TokenKind::Identifier ) {
		Error( line, "unknown chunk, starting with " + receiver.text );
		return;
	}
	Token next = lexer.Next();
	bool isMeta = false;
	if( next.kind == TokenKind::Identifier && next.text == "class" ) {
		isMeta = true;
		next = lexer.Next();
	}
	if( next.kind == TokenKind::Assignment && !isMeta ) {
		Token target = lexer.Next();
		if( target.kind != TokenKind::Identifier ) {
			Error( line, "a global alias must name a global" );
			return;
		}
		if( ExpectEnd( lexer, line ) )
			contents.aliases.push_back( GlobalAlias { receiver.text, target.text, line } );
		return;
	}
	if( next.kind != TokenKind::Keyword ) {
		Error( line, "unknown chunk, starting with " + receiver.text + " " + next.text );
		return;
	}
	if( !isMeta && ( next.text == "subclass:" || next.text == "variableSubclass:" || next.text == "variableByteSubclass:" ) ) {
		ParseDefinition( lexer, receiver.text == "nil" ? "" : receiver.text, next.text, line, contents );
		return;
	}
	ParseClassMessage( lexer, receiver.text, isMeta, next, contents );
}

void ChunkParser::ParseDefinition( SourceLexer& lexer, const std::string& superclassName, const std::string& shapeKeyword, int line, SourceContents& contents )
{
	ClassDefinition definition {};
	definition.superclassName = superclassName;
	definition.shape = shapeKeyword == "subclass:" ? ClassShape::Pointers : shapeKeyword == "variableSubclass:" ? ClassShape::Variable : ClassShape::Bytes;
	definition.file = m_file;
	definition.line = line;
	Token name = lexer.Next();
	if( name.kind != TokenKind::Symbol ) {
		Error( line, "a class definition must name the class with a symbol" );
		return;
	}
	definition.name = name.text;
	std::vector<std::string>* lists[] = { &definition.instanceVariables, &definition.classVariables, &definition.poolNames, &definition.classInstanceVariables };
	const char* keywords[] = { "instanceVariableNames:", "classVariableNames:", "poolDictionaries:", "classInstanceVariableNames:" };
	for( size_t i = 0; i < 4; i++ ) {
		if( !Expect( lexer, TokenKind::Keyword, keywords[ i ], line ) )
			return;
		Token names = lexer.Next();
		if( names.kind != TokenKind::String ) {
			Error( line, std::string( keywords[ i ] ) + " needs a string" );
			return;
		}
		*lists[ i ] = SplitNames( names.text );
	}
	if( !ExpectEnd( lexer, line ) )
		return;
	for( const auto& each : contents.classes ) {
		if( each.name == definition.name ) {
			Error( line, "the class " + definition.name + " is defined twice" );
			return;
		}
	}
	contents.classes.push_back( std::move( definition ) );
}

void ChunkParser::ParseClassMessage( SourceLexer& lexer, const std::string& className, bool isMeta, const Token& keyword, SourceContents& contents )
{
	int line = keyword.line;
	ClassDefinition* definition = FindClass( contents, className, line );
	if( definition == nullptr )
		return;

	if( keyword.text == "methodProtocol:" ) {
		ProtocolDeclaration protocol { "", isMeta, {}, {} };
		Token name = lexer.Next();
		if( name.kind != TokenKind::Symbol ) {
			Error( line, "methodProtocol: needs a symbol" );
			return;
		}
		protocol.name = name.text;
		if( !Expect( lexer, TokenKind::Keyword, "attributes:", line ) || !ParseSymbolArray( lexer, protocol.attributes, line ) ||
			!Expect( lexer, TokenKind::Keyword, "selectors:", line ) || !ParseSymbolArray( lexer, protocol.selectors, line ) || !ExpectEnd( lexer, line ) )
			return;
		definition->protocols.push_back( std::move( protocol ) );
		return;
	}
	if( isMeta ) {
		Error( line, "unknown message to a metaclass: " + keyword.text );
		return;
	}

	if( keyword.text == "guid:" ) {
		// guid: ( GUID fromString: '{...}' ), or IID or CLSID
		if( !Expect( lexer, TokenKind::Punctuation, "(", line ) )
			return;
		Token guidClass = lexer.Next();
		if( guidClass.kind != TokenKind::Identifier || ( guidClass.text != "GUID" && guidClass.text != "IID" && guidClass.text != "CLSID" ) ) {
			Error( line, "guid: needs a GUID, IID or CLSID" );
			return;
		}
		if( !Expect( lexer, TokenKind::Keyword, "fromString:", line ) )
			return;
		Token text = lexer.Next();
		if( text.kind != TokenKind::String || text.text.size() != 38 || text.text.front() != '{' || text.text.back() != '}' ) {
			Error( line, "guid: needs the text of a GUID in braces" );
			return;
		}
		if( !Expect( lexer, TokenKind::Punctuation, ")", line ) || !ExpectEnd( lexer, line ) )
			return;
		definition->guid = text.text;
		definition->guidClass = guidClass.text;
	}
	else if( keyword.text == "comment:" ) {
		Token text = lexer.Next();
		if( text.kind != TokenKind::String ) {
			Error( line, "comment: needs a string" );
			return;
		}
		if( ExpectEnd( lexer, line ) )
			definition->comment = text.text;
	}
	else if( keyword.text == "addClassConstant:" ) {
		Token name = lexer.Next();
		if( name.kind != TokenKind::String || !Expect( lexer, TokenKind::Keyword, "value:", line ) ) {
			Error( line, "addClassConstant: needs a string and value:" );
			return;
		}
		std::string value = std::string( lexer.Remainder() );
		size_t first = value.find_first_not_of( " \t\r\n" );
		size_t last = value.find_last_not_of( " \t\r\n" );
		if( first == std::string::npos ) {
			Error( line, "addClassConstant: needs a value" );
			return;
		}
		definition->constants.push_back( ClassConstant { name.text, value.substr( first, last - first + 1 ), line } );
	}
	else if( keyword.text == "isAbstract:" || keyword.text == "isIndirection:" || keyword.text == "isNullTerminated:" ) {
		Token value = lexer.Next();
		if( value.kind != TokenKind::Identifier || ( value.text != "true" && value.text != "false" ) || !ExpectEnd( lexer, line ) ) {
			Error( line, keyword.text + " needs true or false" );
			return;
		}
		bool& flag = keyword.text == "isAbstract:" ? definition->isAbstract : keyword.text == "isIndirection:" ? definition->isIndirection : definition->isNullTerminated;
		flag = value.text == "true";
	}
	else
		Error( line, "unknown chunk: " + className + " " + keyword.text );
}

size_t ChunkParser::ParseSection( const std::vector<Chunk>& chunks, size_t index, SourceContents& contents )
{
	if( index >= chunks.size() ) {
		Error( chunks[ index - 1 ].line, "a section without a heading" );
		return index;
	}
	const Chunk& heading = chunks[ index ];
	SourceLexer lexer( heading.text, heading.line );
	Token className = lexer.Next();
	int line = className.line;
	Token next = lexer.Next();
	bool isMeta = false;
	if( next.kind == TokenKind::Identifier && next.text == "class" ) {
		isMeta = true;
		next = lexer.Next();
	}
	if( className.kind != TokenKind::Identifier || next.kind != TokenKind::Identifier || !ExpectEnd( lexer, line ) ) {
		Error( line, "unknown section heading: " + heading.text );
		return index + 1;
	}
	if( next.text == "methodsFor" )
		return ParseMethods( chunks, index + 1, className.text, isMeta, contents );
	if( next.text == "categoriesForMethods" )
		return ParseMethodCategories( chunks, index + 1, className.text, isMeta );
	if( next.text == "categoriesForClass" && !isMeta )
		return ParseClassCategories( chunks, index + 1, FindClass( contents, className.text, line ) );
	Error( line, "unknown section heading: " + heading.text );
	return index + 1;
}

size_t ChunkParser::ParseMethods( const std::vector<Chunk>& chunks, size_t index, const std::string& className, bool isMeta, SourceContents& contents )
{
	// Each method follows a blank line; a blank chunk ends the section
	for( ; index < chunks.size(); index++ ) {
		const Chunk& chunk = chunks[ index ];
		if( IsBlank( chunk.text ) )
			return index + 1;
		if( !chunk.text.starts_with( "\r\n\r\n" ) ) {
			Error( chunk.line, "a method must follow a blank line" );
			continue;
		}
		// Like the image, leave out the white space before the method
		size_t start = chunk.text.find_first_not_of( Separators );
		int line = chunk.line + static_cast<int>( std::count( chunk.text.begin(), chunk.text.begin() + start, '\n' ) );
		MethodSource method { className, isMeta, "", chunk.text.substr( start ), {}, m_file, line };
		method.selector = SourceLexer::MethodSelector( method.source );
		if( method.selector.empty() ) {
			Error( method.line, "a method must start with its selector" );
			continue;
		}
		contents.methods.push_back( std::move( method ) );
	}
	Error( chunks.back().line, "the methods of " + className + " don't end" );
	return index;
}

size_t ChunkParser::ParseMethodCategories( const std::vector<Chunk>& chunks, size_t index, const std::string& className, bool isMeta )
{
	// Lines of "selector!category!category! !", ended by a line that holds
	// only "!"
	while( index < chunks.size() ) {
		const Chunk& selectorChunk = chunks[ index++ ];
		if( IsBlank( selectorChunk.text ) )
			return index;
		std::string selector = selectorChunk.text;
		selector = TrimLeft( selector );
		int line = selectorChunk.line + 1;
		if( selector.find_first_of( Separators ) != std::string::npos ) {
			Error( line, "a method category line must start with a selector" );
			return index;
		}
		MethodKey key { className, isMeta, selector };
		if( m_methodCategories.contains( key ) )
			Error( line, "the categories of " + selector + " are given twice" );
		auto& categories = m_methodCategories[ key ];
		m_categoryLines[ key ] = line;
		while( index < chunks.size() && !IsBlank( chunks[ index ].text ) )
			categories.push_back( TrimLeft( chunks[ index++ ].text ) );
		index++;
	}
	Error( chunks.back().line, "the method categories of " + className + " don't end" );
	return index;
}

size_t ChunkParser::ParseClassCategories( const std::vector<Chunk>& chunks, size_t index, ClassDefinition* definition )
{
	while( index < chunks.size() && !IsBlank( chunks[ index ].text ) ) {
		if( definition != nullptr )
			definition->categories.push_back( TrimLeft( chunks[ index ].text ) );
		index++;
	}
	return index + 1;
}

void ChunkParser::ApplyMethodCategories( SourceContents& contents )
{
	for( auto& method : contents.methods ) {
		MethodKey key { method.className, method.isMeta, method.selector };
		auto found = m_methodCategories.find( key );
		if( found == m_methodCategories.end() ) {
			Error( method.line, "the method " + method.className + ( method.isMeta ? " class>>" : ">>" ) + method.selector + " has no categories" );
			continue;
		}
		method.categories = std::move( found->second );
		m_methodCategories.erase( found );
	}
	for( const auto& [ key, categories ] : m_methodCategories )
		Error( m_categoryLines[ key ], "categories for a method that isn't in this file: " + std::get<2>( key ) );
}
