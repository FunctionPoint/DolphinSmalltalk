#pragma once

// BytecodeDisassembler.h: class BytecodeDisassembler, which writes a method's
// bytecodes (Bytecodes.h) to a stream as text, one instruction per line: its
// one-based position, its raw bytes and the decoded instruction with its
// operands. It reads the method through a BytecodeSource, so the VM and the
// compiler share it: the VM disassembles the methods it runs into its
// execution trace (Diagnostics.cpp, with a DisassemblyContext), and the
// compiler the methods it generates (Compiler\CompilerDisassembly.cpp). Both
// are Debug only, and so is BytecodeDisassembler.cpp.

#include "Bytecodes.h"
#include <cstdint>
#include <string>

// What the disassembler reads: a method's bytes, and the names of its instance
// variables, literals and the special selectors, by index. UTF-8 strings.
class BytecodeSource
{
public:
	virtual uint8_t GetBytecode( size_t ip ) const = 0;
	virtual std::string GetInstVar( size_t index ) = 0;
	virtual std::wstring GetLiteralAsString( size_t index ) = 0;
	virtual std::string GetSpecialSelector( size_t index ) = 0;

protected:
	~BytecodeSource() = default;
};

class BytecodeDisassembler
{
public:
	explicit BytecodeDisassembler( BytecodeSource& source );

	// Writes the instruction at ip, and answers its length in bytes
	size_t DisassembleAt( size_t ip, std::wostream& stream ) const;

	// The three parts of a line, for callers that add to it (the compiler)
	void EmitIp( size_t ip, std::wostream& stream ) const;
	size_t EmitRawBytes( size_t ip, std::wostream& stream ) const;
	void EmitDecodedInstructionAt( size_t ip, std::wostream& stream ) const;

private:
	enum class JumpType {
		Jump,
		JumpIfTrue,
		JumpIfFalse,
		JumpIfNil,
		JumpIfNotNil
	};

	uint8_t GetBytecode( size_t ip ) const;
	OpCode GetOpCode( size_t ip ) const;

	static void PrintJumpInstruction( std::wostream& stream, JumpType jumpType, int16_t offset, size_t target );
	void PrintStaticInstruction( std::wostream& stream, const char* type, size_t index ) const;
	void PrintInstVarInstruction( std::wostream& stream, const char* type, size_t index ) const;
	void PrintSendInstruction( std::wostream& stream, int index, int argumentCount ) const;
	static void PrintTempInstruction( std::wostream& stream, const char* type, size_t index );
	static void PrintPushImmediate( std::wostream& stream, int value, int byteSize );

	BytecodeSource& m_source;
};
