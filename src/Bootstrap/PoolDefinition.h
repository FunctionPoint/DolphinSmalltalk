#pragma once

// PoolDefinition.h: a pool of constants, as its source file defines it

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

enum class PoolValueKind
{
	Number,
	String,
	Boolean,
	// An object in binary form (Object fromBinaryStoreBytes:), which only
	// Smalltalk can read: its bytes are in the constant's bytes
	Binary
};

struct PoolConstant
{
	std::string key;
	// The value as source, or for a binary value the base 64 text of its bytes
	std::string value;
	PoolValueKind kind;
	int line;
	// The decoded bytes of a binary value
	std::vector<std::uint8_t> bytes;
};

struct PoolDefinition
{
	std::string name;
	// PoolConstantsDictionary, or PoolDictionary for a pool whose values can
	// change
	std::string className;
	std::vector<PoolConstant> constants;
	std::filesystem::path file;
};
