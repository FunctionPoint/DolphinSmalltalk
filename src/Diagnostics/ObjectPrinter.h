#pragma once

// ObjectPrinter.h: the debug printers for Smalltalk objects
// (ObjectPrinter.cpp), which write a readable form of an object to a wide
// stream, for the trace stream and the crash dumps. The printer for an Ote*
// looks at the object's class and uses the printer for its kind of object;
// it also reports nil, freed objects and objects or classes it can't read,
// so it is safe to use on a damaged object memory.

#include "OteTypes.h"

#include <iosfwd>
#include <string>

// Any object: dispatches on its class to the printers below
std::wostream& operator<<( std::wostream& stream, const Ote* ote );

// UTF-8 text, with unprintable characters in hex
std::wostream& operator<<( std::wostream& stream, const std::string& str );

std::wostream& operator<<( std::wostream& stream, const StringOte* oteChars );
std::wostream& operator<<( std::wostream& stream, const AnsiStringOte* ote );
std::wostream& operator<<( std::wostream& stream, const Utf8StringOte* ote );
std::wostream& operator<<( std::wostream& stream, const Utf16StringOte* ote );
std::wostream& operator<<( std::wostream& stream, const SymbolOte* ote );
std::wostream& operator<<( std::wostream& stream, const CharOte* ote );
std::wostream& operator<<( std::wostream& stream, const LargeIntegerOte* ote );
std::wostream& operator<<( std::wostream& stream, const FloatOte* ote );

std::wostream& operator<<( std::wostream& stream, const St::Class& cl );
std::wostream& operator<<( std::wostream& stream, const ClassOte* ote );
std::wostream& operator<<( std::wostream& stream, const St::MetaClass& meta );
std::wostream& operator<<( std::wostream& stream, const BehaviorOte* ote );

std::wostream& operator<<( std::wostream& stream, const St::CompiledMethod& method );
std::wostream& operator<<( std::wostream& stream, const MethodOte* ote );
std::wostream& operator<<( std::wostream& stream, const BlockOte* ote );
std::wostream& operator<<( std::wostream& stream, const ContextOte* ote );
std::wostream& operator<<( std::wostream& stream, const ProcessOte* ote );
std::wostream& operator<<( std::wostream& stream, const MessageOte* ote );
std::wostream& operator<<( std::wostream& stream, const VariableBindingOte* ote );
std::wostream& operator<<( std::wostream& stream, const HandleOte* ote );

// The first 40 elements; arrays nested more than 3 deep (which includes an
// array that contains itself) are shown as #(...)
std::wostream& operator<<( std::wostream& stream, const ArrayOte* ote );

// A stack frame: its registers, the method and receiver, and the arguments
// and temporaries. It needs the frame's process, as a frame refers to places in
// the stack by their index.
std::wostream& PrintFrame( std::wostream& stream, const St::Process* process, const St::StackFrame* pFrame );
