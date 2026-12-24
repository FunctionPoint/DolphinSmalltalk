#pragma once

// PackageReader.h: reading a package from its package file, class files and
// global files (PackageReader.cpp)

#include "Chunk.h"
#include "PackageDescription.h"
#include "ReadErrors.h"
#include "SourceLexer.h"

#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>

class PackageReader
{
public:
	PackageReader( const std::filesystem::path& root, ReadErrors& errors );

	// Read the package file, relative to the installation folder, and the
	// files of its classes and globals. Answers false if there were errors.
	bool Read( const std::filesystem::path& file, PackageDescription& package );

	// Read the base package, which has no package file: its classes are
	// defined in DolphinClasses.st in the folder, and every other .st file
	// there defines one of its pools
	bool ReadBase( const std::filesystem::path& folder, PackageDescription& package );

private:
	void ParseHeader( const Chunk& chunk, PackageDescription& package );
	void ParseKeyword( SourceLexer& lexer, const Token& keyword, PackageDescription& package );
	bool ParseAddList( SourceLexer& lexer, const std::function<bool( const Token& )>& addItem );
	bool ParseStringArray( SourceLexer& lexer, int line, std::vector<std::string>& strings );
	void ReadClassFiles( const std::filesystem::path& folder, PackageDescription& package );
	void ReadClassFile( const std::filesystem::path& file, const std::string& className, PackageDescription& package );
	void ReadGlobals( const std::filesystem::path& folder, PackageDescription& package );
	void CheckBody( PackageDescription& package );
	std::filesystem::path ClassFile( const std::filesystem::path& folder, const std::string& className, int line );
	const std::vector<std::string>& FolderFiles( const std::filesystem::path& folder );
	void Error( int line, const std::string& message );

	static bool Is( const Token& token, TokenKind kind, std::string_view text );

	std::filesystem::path m_root;
	ReadErrors& m_errors;
	std::filesystem::path m_file;
	std::map<std::filesystem::path, std::vector<std::string>> m_folderFiles;
};
