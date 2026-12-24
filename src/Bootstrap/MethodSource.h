#pragma once

// MethodSource.h: the source of a method, as a class file or a package file holds
// it, with its method categories

#include <filesystem>
#include <string>
#include <vector>

struct MethodSource
{
	std::string className;
	bool isMeta;
	std::string selector;
	std::string source;
	std::vector<std::string> categories;
	std::filesystem::path file;
	int line;
};
