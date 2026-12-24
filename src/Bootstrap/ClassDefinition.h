#pragma once

// ClassDefinition.h: a class as the class files and the package files define it

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

// The kind of instances: named variables only, also indexed pointers, or also
// indexed bytes (subclass:, variableSubclass:, variableByteSubclass:)
enum class ClassShape
{
	Pointers,
	Variable,
	Bytes
};

// A class constant (addClassConstant:value:), with its value as source
struct ClassConstant
{
	std::string name;
	std::string value;
	int line;
};

// A protocol that the class or its metaclass conforms to (methodProtocol:
// attributes: selectors:)
struct ProtocolDeclaration
{
	std::string name;
	bool isMeta;
	std::vector<std::string> attributes;
	std::vector<std::string> selectors;
};

struct ClassDefinition
{
	std::string name;
	// Empty for a class without a superclass (nil subclass:)
	std::string superclassName;
	ClassShape shape;
	std::vector<std::string> instanceVariables;
	std::vector<std::string> classVariables;
	std::vector<std::string> poolNames;
	std::vector<std::string> classInstanceVariables;
	// The text of the GUID, as in {87b4c4b7-026e-11d3-9fd7-00a0cc3e4a32}, or
	// empty; and the class that makes it (GUID, IID or CLSID)
	std::string guid;
	std::string guidClass;
	// Absent if the class file doesn't set the comment
	std::optional<std::string> comment;
	std::vector<std::string> categories;
	std::vector<ClassConstant> constants;
	std::vector<ProtocolDeclaration> protocols;
	bool isAbstract;
	bool isIndirection;
	bool isNullTerminated;
	std::filesystem::path file;
	int line;
};
