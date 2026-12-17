// CompilerApi.cpp : the Smalltalk compiler's entry points (CompilerApi.h).
//
// The compiler is built into Dolphin.exe with the VM. The VM (CompilerExports.cpp) compiles through
// CompileForClass and CompileForEval, which create a compiler for the one compilation and delete it afterwards; the
// compiler calls back into the VM through the functions of class VmApi (VmApi.h).

#include "pch.h"
#include "Environment.h"
#include "VmApi.h"

#include "Compiler.h"

#include <memory>

ObjectPtr CompileForClass( Oop compilerOop, LPCSTR szSource, ObjectPtr aClass, CompilerFlags flags, Oop notifier )
{
	std::unique_ptr<Compiler> compiler( new Compiler );
	return compiler->CompileForClass( compilerOop, szSource, aClass, flags, notifier );
}

ObjectPtr CompileForEval( Oop compilerOop, LPCSTR szSource, ObjectPtr aClass, ObjectPtr aWorkspacePool, CompilerFlags flags, Oop notifier )
{
	std::unique_ptr<Compiler> compiler( new Compiler );
	return compiler->CompileForEval( compilerOop, szSource, aClass, aWorkspacePool, flags, notifier );
}
