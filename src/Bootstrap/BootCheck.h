#pragma once

// BootCheck.h: the modes -bootcheck and -kernelcheck of Dolphin.exe, which read
// the sources of the product and report what they hold (BootCheck.cpp), and
// what the kernel made from them holds (BootCheckKernel.cpp)

#include "OteTypes.h"
#include "ProductSources.h"
#include "ReadErrors.h"

#include <filesystem>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

class KernelBuilder;

class BootCheck
{
public:
	// Read the sources of the product, write a line for each package and one
	// for each error to the standard output, and answer the number of errors
	// as the exit code
	static int Run( const ProductSources& sources );

	// Make the kernel from the base package in an empty object memory and start
	// the VM on it, write a line for each of its classes, methods, globals and
	// pool constants and one for each error to the standard output, and answer
	// the number of errors as the exit code. Without errors, the VM then runs
	// the first process. Without an image, that quits with the exit code 0;
	// with one, it starts the session, which boots the product and saves it as
	// that image. The arguments from first on are those of -kernelcheck: the
	// image, then the sources, as for -bootstrap. arguments is the command
	// line, for the VM.
	static int RunKernel( const std::vector<std::wstring>& arguments, size_t first );

private:
	static void WriteClass( std::ostringstream& out, PointersOte* behavior, bool isMeta );
	static void WriteMethods( std::ostringstream& out, PointersOte* behavior, const std::string& name );
	static void WriteEmptyBlock( std::ostringstream& out, const char* name, const BlockOte* block );
	static void WriteGlobals( std::ostringstream& out, const KernelBuilder& builder );
	static void CheckLookups( const KernelBuilder& builder, ReadErrors& errors );
	static std::string_view Text( Oop string );
	static std::string Names( Oop collection, bool isPool );
	static std::string Guid( Oop guid );
	static std::string Literal( Oop value );
	static std::string BytesLiteral( const uint8_t* bytes, size_t size );
	static std::string SymbolPrintString( std::string_view name );
	static std::string StringPrintString( std::string_view text );
	static std::string FloatPrintString( double value );
	static std::string LargeIntegerPrintString( const LargeIntegerOte* integer );
	static std::string ClassNameOf( Oop object );
	static size_t FixedFieldsOf( PointersOte* object );
};
