// PackageReader.cpp: reading a package from its package file, class files and
// global files (PackageReader.h)
//
// The header of a package file is its first chunk, a fixed sequence of
// statements to the variable package. The rest is in chunk format, as
// ChunkParser reads it: forward definitions of the classes, global aliases and
// loose methods. Each class is in a file of its own in the folder of the
// package file, <Name>.cls; or, where the class overrides fileOutStem because
// Windows would confuse the name with that of a class that differs only in
// case, <Name> followed by _struct or a number. Each global has
// a file in that folder too, unless it is a global alias: <Name>.stb for a
// binary global, else <Name>.st, which defines a pool.

#include "pch.h"
#include "Ist.h"
#include "PackageReader.h"
#include "ChunkFile.h"
#include "ChunkParser.h"
#include "PoolReader.h"

#include <algorithm>
#include <set>
#include <tuple>

PackageReader::PackageReader( const std::filesystem::path& root, ReadErrors& errors ) :
	m_root( root ),
	m_errors( errors )
{
}

void PackageReader::Error( int line, const std::string& message )
{
	m_errors.Add( m_file, line, message );
}

bool PackageReader::Is( const Token& token, TokenKind kind, std::string_view text )
{
	return token.kind == kind && token.text == text;
}

bool PackageReader::Read( const std::filesystem::path& file, PackageDescription& package )
{
	size_t errorCount = m_errors.Count();
	m_file = file;
	package.file = file;
	std::string text;
	if( !ChunkFile::ReadText( m_root, file, m_errors, text ) )
		return false;
	std::vector<Chunk> chunks = ChunkFile::Split( text, 1, file, m_errors );
	if( chunks.empty() ) {
		Error( 0, "the package file is empty" );
		return false;
	}
	ParseHeader( chunks.front(), package );
	ChunkParser parser( file, m_errors );
	parser.Parse( std::vector<Chunk>( chunks.begin() + 1, chunks.end() ), package.body );

	std::filesystem::path folder = file.parent_path();
	ReadClassFiles( folder, package );
	ReadGlobals( folder, package );
	m_file = file;
	CheckBody( package );
	return m_errors.Count() == errorCount;
}

bool PackageReader::ReadBase( const std::filesystem::path& folder, PackageDescription& package )
{
	size_t errorCount = m_errors.Count();
	std::filesystem::path definitions = folder / "DolphinClasses.st";
	m_file = definitions;
	package.name = "Dolphin";
	package.file = folder / "Dolphin.pax";
	std::string text;
	if( !ChunkFile::ReadText( m_root, definitions, m_errors, text ) )
		return false;
	ChunkParser parser( definitions, m_errors );
	parser.Parse( ChunkFile::Split( text, 1, definitions, m_errors ), package.body );
	if( !package.body.aliases.empty() || !package.body.methods.empty() )
		Error( 0, "may only define classes" );
	for( const auto& each : package.body.classes )
		package.classNames.push_back( each.name );
	ReadClassFiles( folder, package );

	for( const auto& name : FolderFiles( folder ) ) {
		std::filesystem::path file = folder / name;
		if( file.extension() == ".st" && name != "DolphinClasses.st" ) {
			PoolDefinition pool;
			PoolReader::Read( m_root, file, m_errors, pool );
			package.globalNames.push_back( pool.name );
			package.pools.push_back( std::move( pool ) );
		}
	}
	return m_errors.Count() == errorCount;
}

void PackageReader::ParseHeader( const Chunk& chunk, PackageDescription& package )
{
	SourceLexer lexer( chunk.text, chunk.line );
	Token bar1 = lexer.Next();
	Token variable = lexer.Next();
	Token bar2 = lexer.Next();
	if( !Is( bar1, TokenKind::Punctuation, "|" ) || !Is( variable, TokenKind::Identifier, "package" ) || !Is( bar2, TokenKind::Punctuation, "|" ) ) {
		Error( bar1.line, "the header must start with | package |" );
		return;
	}
	bool named = false;
	for( ;; ) {
		Token receiver = lexer.Next();
		int line = receiver.line;
		if( receiver.kind == TokenKind::End ) {
			Error( line, "the header must end with package" );
			return;
		}
		if( !Is( receiver, TokenKind::Identifier, "package" ) ) {
			Error( line, "a statement of the header must start with package, not " + receiver.text );
			return;
		}
		Token message = lexer.Next();
		if( message.kind == TokenKind::End ) {
			if( !named )
				Error( line, "the header doesn't name the package" );
			return;
		}
		if( message.kind == TokenKind::Assignment ) {
			// package := Package name: 'Name'.
			Token packageClass = lexer.Next();
			Token nameKeyword = lexer.Next();
			Token name = lexer.Next();
			if( named || !Is( packageClass, TokenKind::Identifier, "Package" ) || !Is( nameKeyword, TokenKind::Keyword, "name:" ) || name.kind != TokenKind::String ) {
				Error( line, "expected package := Package name: 'name'" );
				return;
			}
			package.name = name.text;
			named = true;
		}
		else if( !named ) {
			Error( line, "the header must name the package first" );
			return;
		}
		else if( message.kind == TokenKind::Identifier ) {
			// package classNames add: #Name; ...; yourself.
			bool done = false;
			if( message.text == "classNames" || message.text == "globalNames" ) {
				auto& names = message.text == "classNames" ? package.classNames : package.globalNames;
				if( !names.empty() )
					Error( line, message.text + " is given twice" );
				done = ParseAddList( lexer, [ & ]( const Token& item ) {
					if( item.kind != TokenKind::Symbol )
						return false;
					names.push_back( item.text );
					return true;
				} );
			}
			else if( message.text == "methodNames" ) {
				// add: #Class -> #selector, or add: 'Class class' -> #selector
				done = ParseAddList( lexer, [ & ]( const Token& item ) {
					LooseMethodName name { item.text, false, "" };
					if( item.kind == TokenKind::String && item.text.ends_with( " class" ) ) {
						name.className.resize( name.className.size() - 6 );
						name.isMeta = true;
					}
					else if( item.kind != TokenKind::Symbol )
						return false;
					Token arrow = lexer.Next();
					Token selector = lexer.Next();
					if( !Is( arrow, TokenKind::BinarySelector, "->" ) || selector.kind != TokenKind::Symbol )
						return false;
					name.selector = selector.text;
					package.methodNames.push_back( std::move( name ) );
					return true;
				} );
			}
			else {
				Error( line, "unknown message package " + message.text );
				return;
			}
			if( !done )
				return;
		}
		else if( message.kind == TokenKind::Keyword ) {
			// A cascade of keyword messages
			for( ;; ) {
				size_t errorCount = m_errors.Count();
				ParseKeyword( lexer, message, package );
				if( m_errors.Count() != errorCount )
					return;
				if( !Is( lexer.Peek(), TokenKind::Punctuation, ";" ) )
					break;
				lexer.Next();
				message = lexer.Next();
				if( message.kind != TokenKind::Keyword ) {
					Error( message.line, "expected a keyword message after ;" );
					return;
				}
			}
		}
		else {
			Error( line, "unknown statement in the header" );
			return;
		}
		Token period = lexer.Next();
		if( !Is( period, TokenKind::Punctuation, "." ) ) {
			Error( period.line, "expected . but found " + period.text );
			return;
		}
	}
}

void PackageReader::ParseKeyword( SourceLexer& lexer, const Token& keyword, PackageDescription& package )
{
	int line = keyword.line;
	const std::string& name = keyword.text;
	Token value = lexer.Next();
	if( name == "paxVersion:" && value.kind == TokenKind::Number && value.text == "1" )
		package.paxVersion = 1;
	else if( name == "preDeclareClassesOnLoad:" && ( Is( value, TokenKind::Identifier, "true" ) || Is( value, TokenKind::Identifier, "false" ) ) )
		package.preDeclareClassesOnLoad = value.text == "true";
	else if( name == "bootClassName:" && value.kind == TokenKind::Symbol )
		package.bootClassName = value.text;
	else if( name == "basicComment:" && value.kind == TokenKind::String )
		package.comment = value.text;
	else if( name == "basicPackageVersion:" && value.kind == TokenKind::String )
		package.version = value.text;
	else if( name == "basicScriptAt:" && value.kind == TokenKind::Symbol ) {
		Token put = lexer.Next();
		Token script = lexer.Next();
		if( !Is( put, TokenKind::Keyword, "put:" ) || script.kind != TokenKind::String ) {
			Error( line, "expected basicScriptAt: #name put: 'script'" );
			return;
		}
		for( const auto& each : package.scripts ) {
			if( each.first == value.text )
				Error( line, "the script " + value.text + " is given twice" );
		}
		package.scripts.emplace_back( value.text, script.text );
	}
	else if( ( name == "setPrerequisites:" || name == "setManualPrerequisites:" ) && value.kind == TokenKind::LiteralArray )
		ParseStringArray( lexer, line, name == "setPrerequisites:" ? package.prerequisites : package.manualPrerequisites );
	else if( ( name == "binaryGlobalNames:" || name == "globalAliases:" ) && Is( value, TokenKind::Punctuation, "(" ) ) {
		// ( Set new add: #Name; ...; yourself )
		auto& names = name == "binaryGlobalNames:" ? package.binaryGlobalNames : package.globalAliasNames;
		Token set = lexer.Next();
		Token newMessage = lexer.Next();
		if( !Is( set, TokenKind::Identifier, "Set" ) || !Is( newMessage, TokenKind::Identifier, "new" ) ) {
			Error( line, name + " needs a new Set" );
			return;
		}
		bool done = ParseAddList( lexer, [ & ]( const Token& item ) {
			if( item.kind != TokenKind::Symbol )
				return false;
			names.push_back( item.text );
			return true;
		} );
		if( done && !Is( lexer.Next(), TokenKind::Punctuation, ")" ) )
			Error( line, "expected ) after yourself" );
	}
	else
		Error( line, "unknown message package " + name + " " + value.text );
}

bool PackageReader::ParseAddList( SourceLexer& lexer, const std::function<bool( const Token& )>& addItem )
{
	// add: item; add: item; yourself
	for( ;; ) {
		Token message = lexer.Next();
		if( Is( message, TokenKind::Identifier, "yourself" ) )
			return true;
		if( !Is( message, TokenKind::Keyword, "add:" ) ) {
			Error( message.line, "expected add: or yourself but found " + message.text );
			return false;
		}
		Token item = lexer.Next();
		if( !addItem( item ) ) {
			Error( item.line, "unexpected item " + item.text );
			return false;
		}
		Token separator = lexer.Next();
		if( !Is( separator, TokenKind::Punctuation, ";" ) ) {
			Error( separator.line, "expected ; but found " + separator.text );
			return false;
		}
	}
}

bool PackageReader::ParseStringArray( SourceLexer& lexer, int line, std::vector<std::string>& strings )
{
	if( !strings.empty() )
		Error( line, "the prerequisites are given twice" );
	for( ;; ) {
		Token token = lexer.Next();
		if( Is( token, TokenKind::Punctuation, ")" ) )
			return true;
		if( token.kind != TokenKind::String ) {
			Error( token.line, "expected a string but found " + token.text );
			return false;
		}
		strings.push_back( token.text );
	}
}

const std::vector<std::string>& PackageReader::FolderFiles( const std::filesystem::path& folder )
{
	auto found = m_folderFiles.find( folder );
	if( found != m_folderFiles.end() )
		return found->second;
	std::vector<std::string>& names = m_folderFiles[ folder ];
	std::error_code error;
	for( const auto& entry : std::filesystem::directory_iterator( m_root / folder, error ) ) {
		if( entry.is_regular_file() )
			names.push_back( entry.path().filename().string() );
	}
	std::sort( names.begin(), names.end() );
	return names;
}

std::filesystem::path PackageReader::ClassFile( const std::filesystem::path& folder, const std::string& className, int line )
{
	// Windows doesn't distinguish the case of file names, so look for the name
	// exactly first, then for a stem with a suffix in any case
	const auto& names = FolderFiles( folder );
	if( std::binary_search( names.begin(), names.end(), className + ".cls" ) )
		return folder / ( className + ".cls" );
	auto lower = []( std::string text ) {
		std::transform( text.begin(), text.end(), text.begin(), []( char ch ) { return static_cast<char>( ::tolower( static_cast<unsigned char>( ch ) ) ); } );
		return text;
	};
	const std::string stem = lower( className );
	std::vector<std::string> suffixed;
	for( const auto& name : names ) {
		std::string lowerName = lower( name );
		if( !lowerName.starts_with( stem ) || !lowerName.ends_with( ".cls" ) )
			continue;
		std::string suffix = lowerName.substr( stem.size(), lowerName.size() - stem.size() - 4 );
		if( suffix == "_struct" || ( !suffix.empty() && suffix.find_first_not_of( "0123456789" ) == std::string::npos ) )
			suffixed.push_back( name );
	}
	if( suffixed.size() == 1 )
		return folder / suffixed.front();
	Error( line, suffixed.empty() ? "there is no class file for " + className : "there are several class files for " + className );
	return {};
}

void PackageReader::ReadClassFiles( const std::filesystem::path& folder, PackageDescription& package )
{
	std::set<std::string> names;
	for( const auto& name : package.classNames ) {
		if( !names.insert( name ).second ) {
			Error( 0, "the class " + name + " is listed twice" );
			continue;
		}
		std::filesystem::path file = ClassFile( folder, name, 0 );
		if( !file.empty() )
			ReadClassFile( file, name, package );
	}
}

void PackageReader::ReadClassFile( const std::filesystem::path& file, const std::string& className, PackageDescription& package )
{
	std::string text;
	if( !ChunkFile::ReadText( m_root, file, m_errors, text ) )
		return;
	SourceContents contents;
	ChunkParser parser( file, m_errors );
	parser.Parse( ChunkFile::Split( text, 1, file, m_errors ), contents );
	if( contents.classes.size() != 1 || contents.classes.front().name != className ) {
		m_errors.Add( file, 0, "must define the class " + className + " and no other" );
		return;
	}
	if( !contents.aliases.empty() )
		m_errors.Add( file, contents.aliases.front().line, "a class file can't define global aliases" );
	for( auto& method : contents.methods ) {
		if( method.className != className )
			m_errors.Add( file, method.line, "the method " + method.selector + " belongs to " + method.className + ", not to " + className );
		else
			package.methods.push_back( std::move( method ) );
	}
	package.classes.push_back( std::move( contents.classes.front() ) );
}

void PackageReader::ReadGlobals( const std::filesystem::path& folder, PackageDescription& package )
{
	std::set<std::string> binary( package.binaryGlobalNames.begin(), package.binaryGlobalNames.end() );
	std::set<std::string> globals( package.globalNames.begin(), package.globalNames.end() );
	for( const auto& name : package.binaryGlobalNames ) {
		if( !globals.contains( name ) )
			Error( 0, "the binary global " + name + " isn't one of the globals" );
	}
	std::set<std::string> aliases( package.globalAliasNames.begin(), package.globalAliasNames.end() );
	for( const auto& name : aliases ) {
		if( !globals.contains( name ) )
			Error( 0, "the global alias " + name + " isn't one of the globals" );
	}
	const auto& names = FolderFiles( folder );
	for( const auto& name : package.globalNames ) {
		// An alias is defined in the package file itself
		if( aliases.contains( name ) )
			continue;
		std::string fileName = name + ( binary.contains( name ) ? ".stb" : ".st" );
		if( !std::binary_search( names.begin(), names.end(), fileName ) ) {
			Error( 0, "there is no file " + fileName + " for the global " + name );
			continue;
		}
		if( binary.contains( name ) )
			package.binaryGlobalFiles.push_back( folder / fileName );
		else {
			PoolDefinition pool;
			PoolReader::Read( m_root, folder / fileName, m_errors, pool );
			package.pools.push_back( std::move( pool ) );
		}
	}
}

void PackageReader::CheckBody( PackageDescription& package )
{
	// The forward definitions must be those of the classes, and agree with
	// their class files
	std::set<std::string> classNames( package.classNames.begin(), package.classNames.end() );
	for( const auto& forward : package.body.classes ) {
		if( !classNames.contains( forward.name ) ) {
			Error( forward.line, "the class " + forward.name + " isn't one of the package's classes" );
			continue;
		}
		for( const auto& definition : package.classes ) {
			if( definition.name == forward.name &&
				( definition.superclassName != forward.superclassName || definition.shape != forward.shape ||
					definition.instanceVariables != forward.instanceVariables || definition.classVariables != forward.classVariables ||
					definition.poolNames != forward.poolNames || definition.classInstanceVariables != forward.classInstanceVariables ) )
				Error( forward.line, "the definition of " + forward.name + " differs from that in its class file" );
		}
	}
	if( package.body.classes.size() != package.classNames.size() )
		Error( 0, "the package file defines " + std::to_string( package.body.classes.size() ) + " classes, but lists " +
					  std::to_string( package.classNames.size() ) );

	// The loose methods must be those that the header lists
	using Key = std::tuple<std::string, bool, std::string>;
	std::set<Key> listed;
	for( const auto& name : package.methodNames ) {
		if( !listed.insert( Key { name.className, name.isMeta, name.selector } ).second )
			Error( 0, "the loose method " + name.className + ">>" + name.selector + " is listed twice" );
	}
	for( const auto& method : package.body.methods ) {
		if( listed.erase( Key { method.className, method.isMeta, method.selector } ) == 0 )
			Error( method.line, "the method " + method.className + ( method.isMeta ? " class>>" : ">>" ) + method.selector + " isn't listed" );
	}
	for( const auto& [ className, isMeta, selector ] : listed )
		Error( 0, "the listed method " + className + ( isMeta ? " class>>" : ">>" ) + selector + " isn't in the package file" );

	// And so must the aliases
	std::set<std::string> aliasNames( package.globalAliasNames.begin(), package.globalAliasNames.end() );
	for( const auto& alias : package.body.aliases ) {
		if( aliasNames.erase( alias.name ) == 0 )
			Error( alias.line, "the alias " + alias.name + " isn't listed" );
	}
	for( const auto& name : aliasNames )
		Error( 0, "the listed alias " + name + " isn't in the package file" );
}
