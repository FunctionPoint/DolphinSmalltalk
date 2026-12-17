#pragma once

// Diagnostics.h: reports on the interpreter's state, for crash dumps and debug tracing (Diagnostics.cpp): the active
// context and stack, stack traces, the printString of an object and, in the Debug VM, method disassembly. They read
// the interpreter's registers, so Diagnostics is a friend of Interpreter.

#include "OteTypes.h"

#include <ostream>
#include <string>

class Diagnostics
{
public:
	// The interpreter's registers (process, method, IP, SP, frames, selector), after saving the context of a fault
	static void DumpContext( EXCEPTION_POINTERS* pExceptionInfo, std::wostream& logStream );
	static void DumpContext( std::wostream& logStream );

	// The top nStackDepth slots of the active process' stack
	static void DumpStack( std::wostream& logStream, size_t nStackDepth );

	// One slot of a process's stack: its address and index, and the object in it
	static void DumpStackEntry( Oop* sp, St::Process* pProc, std::wostream& stream );

	// The frames from pFrame (or the active frame) down, at most depth of them
	static void StackTraceOn( std::wostream& dc, size_t depth );

	// The printString of an object, for debug tracing
	static std::wstring PrintString( Oop oop );

#ifdef _DEBUG
	// The printString of the active method (in a buffer reused by the next call)
	static const wchar_t* ActiveMethod();

	// Disassemble a method, to pstream or the trace stream; or one instruction of it
	static void DecodeMethod( St::CompiledMethod* method, std::wostream* pstream = nullptr );
	static void DecodeMethodAt( St::CompiledMethod* method, size_t ip, std::wostream& stream );
#endif
};
