#pragma once

// ExecutionTrace.h: the Debug VM's execution trace (ExecutionTrace.cpp). Its
// level is 0 (off) unless set from the debugger or through the ExecutionTrace
// export. At a positive level the interpreter traces each method activation
// and return, and each instruction with the top of the stack; higher levels
// trace more (method listings at 2, lookups and process switches), and above 3
// the stack and the reference counts are checked at every instruction. A
// negative level does the checks of the same positive level without the
// trace. Also the counts of the bytecodes, pairs of bytecodes and primitives
// executed, which are off because they slow every bytecode down: set m_isCounting
// in the debugger to start counting, and call DumpBytecodeCounts or
// DumpPrimitiveCounts there to see the counts.

#ifdef _DEBUG

class Registers;

class ExecutionTrace
{
public:
	// Trace the activation of the method in registers, the return to it, and
	// the instruction at ip, with the stack top at sp
	static void MethodActivated( const Registers& registers );
	static void ReturnedToMethod( const Registers& registers );
	static void Instruction( Registers& registers, uint8_t* ip, Oop* sp );

	// Check the active process's stack and the reference counts (at levels
	// above 3)
	static void CheckStack( Registers& registers );

	// Count an executed bytecode or primitive, and report the counts to the
	// trace stream, optionally clearing them
	static void CountBytecode( unsigned opcode );
	static void CountPrimitive( size_t index );
	static void DumpBytecodeCounts( bool clear );
	static void DumpPrimitiveCounts( bool clear );

	// The level, and setting it, answering the previous level
	static int Level();
	static int SetLevel( int level );

	// Whether bytecodes and primitives are being counted
	static bool IsCounting();

private:
	static int m_level;
	static bool m_isCounting; // Set only from the debugger
	static size_t m_bytecodeCounts[ 256 ];
	static size_t m_bytecodePairCounts[ 256 * 256 ];
	static size_t m_primitiveCounts[ 256 ];
	static unsigned m_lastBytecode;
};

#endif
