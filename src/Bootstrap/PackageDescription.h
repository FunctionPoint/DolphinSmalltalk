#pragma once

// PackageDescription.h: a package as its package file, class files and global
// files describe it

#include "ClassDefinition.h"
#include "MethodSource.h"
#include "PoolDefinition.h"
#include "SourceContents.h"

#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// A loose method that the package file names (methodNames)
struct LooseMethodName
{
	std::string className;
	bool isMeta;
	std::string selector;
};

struct PackageDescription
{
	std::string name;
	// The package file, relative to the installation folder
	std::filesystem::path file;
	int paxVersion;
	std::string comment;
	std::string version;
	std::string bootClassName;
	std::optional<bool> preDeclareClassesOnLoad;
	std::vector<std::string> classNames;
	std::vector<LooseMethodName> methodNames;
	std::vector<std::string> globalNames;
	std::vector<std::string> binaryGlobalNames;
	std::vector<std::string> globalAliasNames;
	// Paths of the prerequisite package files, relative to the package's folder
	// and without the extension
	std::vector<std::string> prerequisites;
	std::vector<std::string> manualPrerequisites;
	// The scripts (preinstall, preuninstall, ...), by name
	std::vector<std::pair<std::string, std::string>> scripts;
	// What the package file defines after its header: forward class
	// definitions, global aliases and loose methods
	SourceContents body;
	// The classes of the class files, in the order of classNames, and their
	// methods
	std::vector<ClassDefinition> classes;
	std::vector<MethodSource> methods;
	// The pools among the globals, from their source files
	std::vector<PoolDefinition> pools;
	// The files of the binary globals (STB)
	std::vector<std::filesystem::path> binaryGlobalFiles;
};
