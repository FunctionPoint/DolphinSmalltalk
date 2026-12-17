#pragma once

// CompilerApi.h: the Smalltalk compiler's interface to the VM. The VM compiles
// through CompileForClass (a method of a class) and CompileForEval (an
// expression to evaluate), which CompilerExports.cpp calls for the image and
// CompilerApi.cpp implements, with a Compiler for each compilation. With them
// are what the image and the compiler exchange: the CompilerFlags the image
// passes in, and the codes of the errors, warnings and information the
// compiler reports to the image's notifier, in their reserved ranges (lexical
// errors 1-32, then compile errors, warnings and information). The compiler
// calls back into the VM through VmApi (VmApi.h), the other half of the
// boundary.

#include "VmApi.h"

// The codes the compiler reports to the image's notifier. The image has its own
// copy of them, with the same numbers, in SmalltalkParseErrorCodes: there
// LexError::BadChar is LErrBadChar, ParseError::BadSelector is CErrBadSelector,
// ParseWarning::RedefiningArg is CWarnRedefiningArg, and
// ParseInfo::UnreferencedArg is CInfoUnreferencedArg. So don't change a number,
// and keep each kind in its range.

// Lexical errors: 1 to 32
enum class LexError {
	BadChar = 1,
	CommentNotClosed,
	StringNotClosed,
	ExpectConst,
	ExpectExtendedLiteral,
	ExpectMetaVariable,
	ExpectChar,
	InvalidQualifier,
	QualifiedRefNotClosed,
	BadNumber,
	ExpectCodePoint,
	BadCodePoint
};

// Compile errors: 33 to 999
enum class ParseError {
	TempListNotClosed = 33,
	InvalExprStart,
	NonsenseAtMethodEnd,
	NonsenseAtExprEnd,
	BraceNotClosed,
	ParenNotClosed,
	ExpectMessage,
	UnterminatedStatement,
	ExpectVariable,
	BlockArgListNotClosed,
	BlockNotClosed,
	ExpectPrimIdx,
	BadPrimIdx,
	ExpectCloseTag,
	BadPrimCallType,
	UnsupportedCallConv,
	ExpectFnName,
	ExpectExtType,
	ArgTypeCannotBeVoid,
	NotIndirectable,
	UndefinedClass,
	InvalidStructArg,
	BadExtTypeQualifier,
	InsufficientArgTypes,
	TooManyArgTypes,
	ExpectVfn,
	BadVfn,
	BadTokenInArray,
	ArrayNotClosed,
	BadValueInByteArray,
	ByteArrayNotClosed,
	ErrorInStaticExpression,
	TooManyIfNotNilBlockArgs,
	Internal,
	AssignmentToArgument,
	TooManyArgs,
	TooManyTemps,
	RedefiningPseudoVar,
	Undeclared,
	AssignConstant,
	StaticExprNotClosed,
	BadSelector,
	BadContext = 76,
	IncorrectBlockArgCount,
	ExpectLiteralBlock,
	MethodTooLarge,
	TooManyLiterals,
	BlockNestingTooDeep,
	BadPools = 83,
	DuplicateTempName = 85,
	DuplicateArgName,
	RedefiningArg,
	EmptyConditionBlock
};

// Warnings: 1000 to 1999
enum class ParseWarning {
	RedefiningArg = 1000,
	RedefiningTemp,
	RedefiningInstVar,
	RedefiningStatic,
	MsgUnimplemented,
	UndefinedSelector,
	RestrictedSelector,
	UnreferencedTemp,
	ReadNotWritten,
	ReadBeforeWritten,
	WrittenNotRead,
	ExpectNiladicBlockArg,
	ExpectMonadicBlockArg,
	ExpectMonadicOrNiladicBlockArg,
	ExpectNiladicBlockReceiver,
	Unreachable,
	UnimplementedAbstractMethod,
	UsesBooleanClass,
	MutableIgnored
};

// Information: 2000 to 2999
enum class ParseInfo {
	UnreferencedArg = 2000,
	SupersendsOther,
	HardBreakpoint
};

enum class CompilerFlags {
	Default = 0,
	SyntaxCheckOnly = 0x2,
	NoOptimize = 0x8,
	TextMap = 0x10,
	TempsMap = 0x20,
	DebugMethod = 0x40,
	Boot = 0x80,
	ScanOnly = 0x100,
	Interactive = 0x200,
	SendYourself = 0x400
};

///////////////////////////////////////////////////////////////////////////////
// The compiler's entry points. Each creates a compiler for the one compilation.

// Compile the source text of a method of the class aClass
ObjectPtr CompileForClass( Oop compiler, LPCSTR compiletext, ObjectPtr aClass, CompilerFlags flags, Oop notifier );

// Compile the source text of an expression to evaluate with aClass as the class of self
ObjectPtr CompileForEval( Oop compiler, LPCSTR compiletext, ObjectPtr aClass, ObjectPtr workspacePools, CompilerFlags flags, Oop notifier );
