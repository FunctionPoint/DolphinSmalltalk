#pragma once

// SourceContents.h: what one file in chunk format defines: class definitions,
// global aliases and methods, as ChunkParser reads them

#include "ClassDefinition.h"
#include "MethodSource.h"

#include <string>
#include <vector>

// A global that names another (X := Y), from the section "Global Aliases" of a
// package file
struct GlobalAlias
{
	std::string name;
	std::string target;
	int line;
};

struct SourceContents
{
	std::vector<ClassDefinition> classes;
	std::vector<GlobalAlias> aliases;
	std::vector<MethodSource> methods;
};
