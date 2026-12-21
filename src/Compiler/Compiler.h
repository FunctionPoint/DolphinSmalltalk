#pragma once

// Compiler.h: class Compiler, the Smalltalk compiler. It compiles a method's
// source, or an expression to evaluate, into a CompiledMethod. It's a Lexer
// (Lexer.h) that parses by recursive descent and generates bytecodes as it
// goes (Bytecode.h), keeping track of lexical scopes and temporaries
// (LexicalScope.h). Then it optimises the code, fixes up jumps, temporaries and
// blocks, and builds the method, with its text map and temps map for the
// debugger if asked. Errors and warnings go to the notifier object as
// callbacks. Api\CompilerApi.cpp creates one Compiler for each compilation,
// and the compiler reaches the VM and the image only through VmApi
// (Api\VmApi.h).
//
// Its functions are spread over several files: Compiler.cpp (parsing and code
// generation), CompilerInlinedMessages.cpp (the messages it inlines, such as
// ifTrue: and whileTrue:), CompilerOptimizer.cpp (pass 2 and the
// optimisations), CompilerSupport.cpp (calls into the VM) and
// CompilerDisassembly.cpp (the Debug-only listing).

#include "CompilerApi.h"
#include "ExternalCallFormat.h"
#include "Lexer.h"
#include "LexicalScope.h"
#include "EnumHelpers.h"
#include "Bytecode.h"
#include "TextMap.h"

#include <stack>
#include <valarray>
#include <unordered_map>

typedef std::valarray<ObjectPtr> ObjectPtrArray;

ENABLE_BITMASK_OPERATORS( CompilerFlags )

// Maximum number of literals permitted. Limited by the byte code set, but in
// practice this limit would not be reached because the byte code limit would
// be reached first.
#define LITERAL_LIMIT UINT16_MAX + 1
// Maximum number of arguments (VM limit)
#define ARG_LIMIT UINT8_MAX
// Value (2^6)-1.
// Note that actual limit is 62, since value of 1 indicates that a context with 0 slots
// is required for a far ^-return

#define ENV_TEMP_LIMIT 63

#define GENERATED_TEMP_START u8" "
#define TEMPS_DELIMITER u8'|'

enum class StaticType {
	Cancel = -1,
	NotFound,
	Variable,
	Constant
};

enum class LiteralType {
	ReferenceOnly,
	Normal
};

enum class LoopReceiverType {
	NiladicBlock,
	NonNiladicBlock,
	EmptyBlock,
	Other
};

enum class SendType {
	Other,
	Self,
	Super
};

struct LibCallType {
	LPUTF8 szCallType;
	ExtCall::DeclSpec nCallType;
};

struct TypeDescriptor {
	ExtCall::ArgType type;
	Oop parm;
	TextRange range;
};

class Compiler : public Lexer
{
public:
	Compiler();
	virtual ~Compiler();

	// The compilations, called by the entry points (Api\CompilerApi.cpp)
	ObjectPtr CompileForClass( Oop compiler, const char* compiletext, ObjectPtr aClass, CompilerFlags flags, Oop notifier );
	ObjectPtr CompileForEval( Oop compiler, const char* compiletext, ObjectPtr aClass, ObjectPtr workspacePools, CompilerFlags flags, Oop notifier );

	ObjectPtr CompileExpression( LPUTF8 userexpression, Oop compiler, Oop notifier, Oop contextOop, CompilerFlags flags, size_t& len, textpos_t startAt );
	Oop EvaluateExpression( LPUTF8 text, ObjectPtr method, Oop contextOop, ObjectPtr pools );
	Oop EvaluateExpression( LPUTF8 source, textpos_t start, textpos_t end, ObjectPtr oteMethod, Oop contextOop, ObjectPtr pools );

	// External interface requirements
	void GetContext( ObjectPtr workspacePools );
	void GetInstVars();

	ObjectPtr NewMethod();
	ObjectPtr NewCompiledMethod( ObjectPtr classPointer, size_t numBytes, const StMethodHeader& hdr );

	ObjectPtr GetTextMapObject();
	ObjectPtr GetTempsMapObject();

	// Report a warning, with an object to describe it unless extra is 0
	void Warning( ParseWarning warning, Oop extra = 0 );
	void Warning( const TextRange& range, ParseWarning warning, Oop extra = 0 );
	void Warning( const TextRange& range, ParseWarning warning, std::span<const Oop> extras );

	ObjectPtr InstVarNamesOf( ObjectPtr aBehavior ) /* throws SE_VMCALLBACKUNWIND */;
	ObjectPtr FindDictVariable( ObjectPtr dict, const std::u8string& ) /* throws SE_VMCALLBACKUNWIND */;
	// ObjectPtr FindClass(const std::u8string&)/* throws SE_VMCALLBACKUNWIND */;
	ObjectPtr FindGlobal( const std::u8string& ) /* throws SE_VMCALLBACKUNWIND */;
	ObjectPtr DictAtPut( ObjectPtr dict, const std::u8string&, Oop value ) /* throws SE_VMCALLBACKUNWIND */;
	bool CanUnderstand( ObjectPtr oteBehavior, ObjectPtr oteSelector );
	std::u8string GetString( ObjectPtr oopString );

#ifdef _DEBUG
	// Methods required by the disassembler (CompilerDisassembly.cpp)
	uint8_t GetBytecode( ip_t ip ) const;
	std::u8string GetSpecialSelector( size_t index );
	std::wstring GetLiteralAsString( size_t index );
	std::u8string GetInstVar( size_t index );
#endif

	std::u8string Selector() const;
	bool Ok() const;
	size_t LiteralCount() const;
	bool IsInteractive() const;

	// Special names for compiler and decoder
	static const char* s_specialObjectName[];

private:
	typedef std::unordered_map<Oop, size_t> LiteralMap;
	typedef std::valarray<std::u8string> STRINGARRAY;
	typedef std::vector<LexicalScope*> SCOPELIST;
	typedef std::vector<TextMap> TextMapList;

	ObjectPtr CompileForClassHelper( LPUTF8 compiletext, Oop compiler, Oop notifier, ObjectPtr aClass, CompilerFlags flags = CompilerFlags::Default );
	ObjectPtr CompileForEvaluationHelper( LPUTF8 compiletext, Oop compiler, Oop notifier, ObjectPtr aBehavior, ObjectPtr workspacePools, CompilerFlags = CompilerFlags::Default );

	void SetFlagsAndText( CompilerFlags flags, LPUTF8 text, textpos_t offset );
	void PrepareToCompile( CompilerFlags flags, LPUTF8 text, textpos_t offset, ObjectPtr classPointer, Oop compiler, Oop notifier, ObjectPtr workspacePools, ObjectPtr compiledMethodClass, Oop context = 0 );
	void ReportError( int code, const TextRange& range, std::span<const Oop> extras ) override;
	Oop Notification( int code, const TextRange& range, std::span<const Oop> extras );
	void InternalError( const char* szFile, int line, const TextRange&, const char* szMsg, ... );

	std::u8string ClassName();
	std::u8string GetNameOfClass( Oop oopClass, bool recurse = true );

	// Moved from Interpreter as compiler specific (to ease removal of compiler)
	Oop NewNumber( LPUTF8 textvalue ) const;
	ObjectPtr NewAnsiString( const char* ) const;
	ObjectPtr NewAnsiString( const std::u8string& ) const;
	ObjectPtr NewUtf8String( LPUTF8 ) const;
	ObjectPtr NewUtf8String( const std::u8string& ) const;
	ObjectPtr InternSymbol( LPUTF8 ) const;
	ObjectPtr InternSymbol( const std::u8string& ) const;

	// Lookup
	OpCode FindNameAsSpecialMessage( const std::u8string& ) const;
	bool IsPseudoVariable( const std::u8string& ) const;
	size_t FindNameAsInstanceVariable( const std::u8string& ) const;
	TempVarRef* AddTempRef( const std::u8string& strName, VarRefType refType, const TextRange& refRange, textpos_t expressionEnd );
	StaticType FindNameAsStatic( const std::u8string&, ObjectPtr&, bool autoDefine = false );

	void WarnIfRestrictedSelector( textpos_t start );

	// Code generation
	size_t AddToFrameUnconditional( Oop object, const TextRange& );
	size_t AddToFrame( Oop object, const TextRange&, LiteralType type );
	size_t AddStringToFrame( ObjectPtr string, const TextRange& );
	ObjectPtr AddSymbolToFrame( LPUTF8, const TextRange&, LiteralType refOnly );
	void InsertByte( ip_t pos, uint8_t value, Bytecode::Flags flags, LexicalScope* pScope );
	void RemoveByte( ip_t pos );
	void RemoveBytes( ip_t start, size_t count );
	size_t RemoveInstruction( ip_t pos );
	ip_t GenByte( uint8_t value, Bytecode::Flags flags, LexicalScope* pScope );
	ip_t GenData( uint8_t value );
	ip_t GenInstruction( OpCode basic, uint8_t offset = 0 );
	ip_t GenInstructionExtended( OpCode basic, uint8_t extension );
	ip_t GenLongInstruction( OpCode basic, uint16_t extension );
	void UngenInstruction( ip_t pos );
	void UngenData( ip_t pos, LexicalScope* pScope );

	ip_t GenNop();
	ip_t GenDup();
	ip_t GenPopStack();

	void GenInteger( int64_t val, const TextRange& );
	Oop GenNumber( LPUTF8 textvalue, const TextRange& );
	void GenNumber( Oop, const TextRange& );
	void GenConstant( size_t index );
	void GenLiteralConstant( Oop object, const TextRange& );
	void GenStatic( const ObjectPtr oteStatic, const TextRange& );

	ip_t GenMessage( const std::u8string& pattern, argcount_t argumentCount, textpos_t messageStart );

	ip_t GenJumpInstruction( OpCode basic );
	ip_t GenJump( OpCode basic, ip_t location );
	void SetJumpTarget( ip_t jump, ip_t target );

	ip_t GenTempRefInstruction( OpCode instruction, TempVarRef* pRef );
	size_t GenPushCopiedValue( TempVarDecl* );

	void GenPushSelf();
	void GenPushVariable( const std::u8string&, const TextRange& );
	ip_t GenPushTemp( TempVarRef* );
	ip_t GenPushInstVar( uint8_t index );
	void GenPushStaticVariable( const std::u8string&, const TextRange& );
	void GenPushStaticConstant( ObjectPtr oteBinding, const TextRange& range );
	void GenPushConstant( Oop objectPointer, const TextRange& range );
	bool GenPushImmediate( Oop objectPointer, const TextRange& range );

	void GenPopAndStoreTemp( TempVarRef* );

	ip_t GenStore( const std::u8string&, const TextRange&, textpos_t assignedExpressionStop );
	ip_t GenStoreTemp( TempVarRef* );
	ip_t GenStoreInstVar( uint8_t index );
	ip_t GenStaticStore( const std::u8string&, const TextRange&, textpos_t assignedExpressionStop );

	ip_t GenReturn( OpCode retOp );
	ip_t GenFarReturn();

	// Pass 2 and optimization
	size_t Pass2();
	void RemoveNops();
	void Optimize();
	size_t CombinePairs();
	size_t CombinePairs1();
	size_t CombinePairs2();
	size_t OptimizePairs();
	size_t OptimizeJumps();
	size_t InlineReturns();
	size_t ShortenJumps();
	void FixupJumps();
	void FixupJump( ip_t );
	void InsertImmediateAsFirstLiteral( Oop immediate );

	// Recursive descent parsing
	ObjectPtr ParseMethod();
	ObjectPtr ParseEvalExpression( LexToken );
	void ParseMessagePattern();
	void ParseArgument();
	tempcount_t ParseTemporaries();
	size_t ParseStatements( LexToken, bool popResults = true );
	void ParseBlockStatements();
	void ParseStatement();
	void ParseExpression();
	void ParseAssignment( const std::u8string&, const TextRange& );
	void ParseTerm( textpos_t textPosition );
	void ParseBinaryTerm( textpos_t textPosition );
	void ParseBraceArray( textpos_t textPosition );
	void ParseContinuation( ip_t exprMark, textpos_t textPosition );
	ip_t ParseKeyContinuation( ip_t exprMark, textpos_t textPosition );
	ip_t ParseBinaryContinuation( ip_t exprMark, textpos_t textPosition );
	ip_t ParseUnaryContinuation( ip_t exprMark, textpos_t textPosition );
	void MaybePatchNegativeNumber();
	void MaybePatchLiteralMessage();

	// Parsing for primitive methods
	void ParsePrimitive();

	LibCallType* ParseCallingConvention( const std::u8string& );
	void ParseLibCall( ExtCall::DeclSpec decl, ExtCall::PrimitiveIndex callPrim );
	void ParseVirtualCall( ExtCall::DeclSpec decl );

	argcount_t ParseExtCallArgs( TypeDescriptor args[] );
	void ParseExtCallArgument( TypeDescriptor& out );
	void ParseExternalClass( const std::u8string&, TypeDescriptor& );
	ObjectPtr FindExternalClass( const std::u8string&, const TextRange& );
	ExtCall::ArgType TypeForStructPointer( ObjectPtr oteStructClass );
	ExtCall::ExternalMethodDescriptor& BuildDescriptorLiteral( TypeDescriptor args[], argcount_t argcount, ExtCall::DeclSpec decl, LPUTF8 procName );
	void MangleDescriptorReturnType( TypeDescriptor& retType, const TextRange& );

	void ParseBlock( const textpos_t textPosition );
	argcount_t ParseBlockArguments( const textpos_t textPosition );
	bool ParseIfTrue( const TextRange& );
	bool ParseIfFalse( const TextRange& );
	bool ParseAndCondition( const TextRange& );
	bool ParseOrCondition( const TextRange& );
	bool ParseIfNilBlock( bool noPop );
	bool ParseIfNotNilBlock();
	bool ParseIfNil( const TextRange&, textpos_t );
	bool ParseIfNotNil( const TextRange&, textpos_t );
	template <bool WhileTrue>
	bool ParseWhileLoop( const ip_t mark, const TextRange& receiverRange );
	template <bool>
	bool ParseWhileLoopBlock( const ip_t mark, const TextRange& tokenRange, const TextRange& receiverRange );
	bool ParseRepeatLoop( const ip_t mark, const TextRange& receiverRange );
	bool ParseTimesRepeatLoop( const TextRange&, const textpos_t textStart );
	void ParseToByNumberDo( ip_t toPointer, Oop oopStep, bool bNegativeStep );
	bool ParseToDoBlock( textpos_t, ip_t toPointer );
	bool ParseToByDoBlock( textpos_t, ip_t toPointer, ip_t byPointer = ip_t::zero );
	bool ParseZeroArgOptimizedBlock();
	void ParseOptimizeBlock( argcount_t argc );

	void InlineOptimizedBlock( ip_t nStart, ip_t nStop );
	LoopReceiverType InlineLoopBlock( const ip_t loopmark, const TextRange& );
	size_t PatchBlocks();
	size_t PatchBlockAt( ip_t i );
	void MakeCleanBlockAt( ip_t i );

	ObjectPtr ParseArray();
	ObjectPtr ParseByteArray();
	Oop ParseConstExpression();

	template <bool ignoreNops>
	ip_t PriorInstruction() const;
	bool LastIsPushNil() const;
	bool LastIsPushSmallInteger( intptr_t& value ) const;
	Oop LastIsPushNumber() const;
	Oop IsPushLiteral( ip_t pos ) const;

	// Temporaries
	TempVarDecl* AddTemporary( const std::u8string& name, const TextRange& range, bool isArg );
	TempVarDecl* AddArgument( const std::u8string& name, const TextRange& range );
	TempVarRef* AddOptimizedTemp( const std::u8string& name, const TextRange& range = TextRange() );
	void RenameTemporary( tempcount_t temporary, LPUTF8 newName, const TextRange& range );
	void CheckTemporaryName( const std::u8string&, const TextRange&, bool isArg );
	void PushNewScope( textpos_t textStart, bool bOptimized = false );
	void PushOptimizedScope( textpos_t textStart = textpos_t::npos );
	void PopScope( textpos_t textStop );
	void PopOptimizedScope( textpos_t textStop );
	void DetermineTempUsage();
	TempVarDecl* DeclareTemp( const std::u8string& strName, const TextRange& range );
	void FixupTempRef( ip_t i );
	size_t FixupTempRefs();
	size_t FixupTempsAndBlocks();
	void PatchOptimizedScopes();
	void PatchCleanBlockLiterals( ObjectPtr oteMethod );

	// text map
	size_t AddTextMap( ip_t ip, const TextRange& );
	size_t AddTextMap( ip_t ip, textpos_t textStart, textpos_t textStop );
	bool AdjustTextMapEntry( ip_t ip, ip_t newIp );
	void InsertTextMapEntry( ip_t ip, textpos_t textStart, textpos_t textStop );
	bool RemoveTextMapEntry( ip_t ip );
	bool VoidTextMapEntry( ip_t ip );
	TextMapList::iterator FindTextMapEntry( ip_t ip );
#ifdef _DEBUG
	void AssertValidIpForTextMapEntry( ip_t ip, bool bFinal );
	void VerifyTextMap( bool bFinal = false );
	void VerifyJumps();
	bool IsBlock( Oop oop );
	void Disassemble( std::wostream& stream );
	void Disassemble();
	std::wstring DebugPrintString( Oop );
#else
#define AssertValidIpForTextMapEntry __noop
#define VerifyTextMap __noop
#define VerifyJumps __noop
#define Disassemble __noop
#endif

	void BreakPoint();

	// An entry of the VM's table of well-known objects
	ObjectPtr WellKnownObject( WellKnown entry ) const;

	void MakeQuickMethod( StMethodHeader& hdr, StPrimitives extraIndex );

	// Flags
	bool WantOptimize() const;
	bool WantTextMap() const;
	bool WantTempsMap() const;
	bool WantDebugMethod() const;
	bool WantSyntaxCheckOnly() const;

	size_t CodeSize() const;
	argcount_t ArgumentCount() const;
	bool IsInBlock() const;
	bool IsInOptimizedBlock() const;
	LexicalScope* MethodScope() const;
	ip_t LastIp() const;
	ObjectPtr Nil() const;

	static LibCallType callTypes[ 4 ];

	// Parse state
	bool m_ok; // Parse still ok?
	bool m_instVarsInitialized;
	bool m_isMutable;

	CompilerFlags m_flags; // Compiler flags

	SendType m_sendType; // true if current message is to super

	// Dynamic array of bytecodes
	Bytecodes m_bytecodes;
	ip_t m_codePointer; // Code insert position

	// Dynamic array of literals
	OopVector m_literalFrame; // Literal frame
	LiteralMap m_literals;	  // All literals
	size_t m_literalLimit;

	// Fixed size array of instance vars (determined from class)
	STRINGARRAY m_instVars;

	SCOPELIST m_allScopes;
	LexicalScope* m_pCurrentScope;

	ObjectPtr m_class;			   // The current class to which the compilation applies
	ObjectPtr m_oopWorkspacePools; // Shared pools for associated workspace
	Oop m_context;				   // Compilation context for expression

	std::u8string m_selector; // The current message selector

	uintptr_t m_primitiveIndex; // Index of primitive or zero
	Oop m_compilerObject;		// The object which was the receiver of the primCompile:... message to start compilation

	TextMapList m_textMaps;

	ObjectPtr m_compiledMethodClass; // Class of compiled method to generate
	Oop m_notifier;					 // Notifier object to send compilerError:... callbacks to
};
