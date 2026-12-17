// CompilerExports.cpp: the exports through which the image compiles (CompileForClass and CompileForEval, Vm.def)
//
// The Smalltalk compiler is linked into this executable (CompilerApi.cpp). These functions call the compiler's
// entry points of the same names, which create a compiler for the one compilation. They are in a file of their own,
// apart from the image's other exports (ImageExports.cpp), so that only this one depends on the compiler's interface
// (CompilerApi.h).

#include "pch.h"
#include "Ist.h"

#include "CompilerApi.h"

extern "C" Oop PrimCompileForClass( Oop compilerOop, const char* szSource, Oop aClass, int flags, Oop notifier )
{
	return ToOop( CompileForClass( compilerOop, szSource, FromOop<ObjectPtr>( aClass ), static_cast<CompilerFlags>( flags ), notifier ) );
}

extern "C" Oop PrimCompileForEval( Oop compilerOop, const char* szSource, Oop aClass, Oop aWorkspacePool, int flags, Oop notifier )
{
	return ToOop( CompileForEval( compilerOop, szSource, FromOop<ObjectPtr>( aClass ), FromOop<ObjectPtr>( aWorkspacePool ), static_cast<CompilerFlags>( flags ), notifier ) );
}
