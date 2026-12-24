// PoolReader.cpp: reading the source file of a pool of constants
// (PoolReader.h)
//
// A pool file holds the statements that the image writes:
//	Smalltalk at: #Name put: (PoolConstantsDictionary named: #Name)
// (or a PoolDictionary),
//	Name at: 'key' put: value
//	Name shrink
// A value is a number, a string, true or false, or an object in binary form:
//	(Object fromBinaryStoreBytes: (ByteArray fromBase64String: '...'))

#include "pch.h"
#include "Ist.h"
#include "PoolReader.h"
#include "Base64Decoder.h"
#include "ChunkFile.h"
#include "SourceLexer.h"

#include <set>

bool PoolReader::Read( const std::filesystem::path& root, const std::filesystem::path& file, ReadErrors& errors, PoolDefinition& pool )
{
	size_t errorCount = errors.Count();
	pool.name = file.stem().string();
	pool.file = file;
	std::string text;
	if( !ChunkFile::ReadText( root, file, errors, text ) )
		return false;

	auto is = []( const Token& token, TokenKind kind, std::string_view text ) {
		return token.kind == kind && token.text == text;
	};

	bool defined = false;
	bool shrunk = false;
	std::set<std::string> keys;
	for( const auto& chunk : ChunkFile::Split( text, 1, file, errors ) ) {
		SourceLexer lexer( chunk.text, chunk.line );
		Token first = lexer.Next();
		if( first.kind == TokenKind::End )
			continue;
		int line = first.line;
		auto error = [ & ]( const std::string& message ) {
			errors.Add( file, line, message );
		};
		if( shrunk ) {
			error( "nothing may follow shrink" );
			break;
		}
		if( !defined ) {
			// Smalltalk at: #Name put: (PoolConstantsDictionary named: #Name)
			Token at = lexer.Next();
			Token name = lexer.Next();
			Token put = lexer.Next();
			Token open = lexer.Next();
			Token poolClass = lexer.Next();
			Token named = lexer.Next();
			Token name2 = lexer.Next();
			Token close = lexer.Next();
			if( !is( first, TokenKind::Identifier, "Smalltalk" ) || !is( at, TokenKind::Keyword, "at:" ) || !is( name, TokenKind::Symbol, pool.name ) ||
				!is( put, TokenKind::Keyword, "put:" ) || !is( open, TokenKind::Punctuation, "(" ) ||
				( !is( poolClass, TokenKind::Identifier, "PoolConstantsDictionary" ) && !is( poolClass, TokenKind::Identifier, "PoolDictionary" ) ) ||
				!is( named, TokenKind::Keyword, "named:" ) ||
				!is( name2, TokenKind::Symbol, pool.name ) || !is( close, TokenKind::Punctuation, ")" ) || lexer.Next().kind != TokenKind::End ) {
				error( "the file must start by defining the pool " + pool.name );
				break;
			}
			pool.className = poolClass.text;
			defined = true;
			continue;
		}
		if( !is( first, TokenKind::Identifier, pool.name ) ) {
			error( "a statement must start with " + pool.name );
			continue;
		}
		Token message = lexer.Next();
		if( is( message, TokenKind::Identifier, "shrink" ) && lexer.Next().kind == TokenKind::End ) {
			shrunk = true;
			continue;
		}
		Token key = lexer.Next();
		Token put = lexer.Next();
		if( !is( message, TokenKind::Keyword, "at:" ) || key.kind != TokenKind::String || !is( put, TokenKind::Keyword, "put:" ) ) {
			error( "expected " + pool.name + " at: 'key' put: value" );
			continue;
		}
		PoolConstant constant { key.text, "", PoolValueKind::Number, line };
		Token value = lexer.Next();
		if( value.kind == TokenKind::Number )
			constant.value = value.text;
		else if( value.kind == TokenKind::String ) {
			constant.value = value.text;
			constant.kind = PoolValueKind::String;
		}
		else if( is( value, TokenKind::Identifier, "true" ) || is( value, TokenKind::Identifier, "false" ) ) {
			constant.value = value.text;
			constant.kind = PoolValueKind::Boolean;
		}
		else if( is( value, TokenKind::Punctuation, "(" ) ) {
			Token objectClass = lexer.Next();
			Token fromBinary = lexer.Next();
			Token open = lexer.Next();
			Token byteArray = lexer.Next();
			Token fromBase64 = lexer.Next();
			Token bytes = lexer.Next();
			Token close1 = lexer.Next();
			Token close2 = lexer.Next();
			if( !is( objectClass, TokenKind::Identifier, "Object" ) || !is( fromBinary, TokenKind::Keyword, "fromBinaryStoreBytes:" ) ||
				!is( open, TokenKind::Punctuation, "(" ) || !is( byteArray, TokenKind::Identifier, "ByteArray" ) ||
				!is( fromBase64, TokenKind::Keyword, "fromBase64String:" ) || bytes.kind != TokenKind::String ||
				!is( close1, TokenKind::Punctuation, ")" ) || !is( close2, TokenKind::Punctuation, ")" ) ) {
				error( "unknown value for " + key.text );
				continue;
			}
			if( !Base64Decoder::Decode( bytes.text, constant.bytes ) ) {
				error( "the binary value of " + key.text + " isn't valid base 64" );
				continue;
			}
			constant.value = bytes.text;
			constant.kind = PoolValueKind::Binary;
		}
		else {
			error( "unknown value for " + key.text );
			continue;
		}
		if( lexer.Next().kind != TokenKind::End ) {
			error( "unexpected text after the value of " + key.text );
			continue;
		}
		if( !keys.insert( constant.key ).second )
			error( "the key " + constant.key + " is defined twice" );
		pool.constants.push_back( std::move( constant ) );
	}
	if( !defined && errors.Count() == errorCount )
		errors.Add( file, 0, "doesn't define the pool " + pool.name );
	return errors.Count() == errorCount;
}
