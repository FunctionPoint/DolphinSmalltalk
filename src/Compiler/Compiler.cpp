// Compiler.cpp: the main part of class Compiler (Compiler.h): its entry points
// for compiling a method or an expression, the parser, and the generation of
// bytecodes.

#include "pch.h"
#include "Environment.h"
#include "VmApi.h"

#include "Compiler.h"
#include "RcCompiler.h"
#include "CompilerApi.h"
#include "ModuleInfo.h"

using namespace ExtCall;

// Disable warnings about using SEH
#pragma warning( disable : 4509 )

static const LPUTF8 VarSelf = ( LPUTF8 ) "self";
static const LPUTF8 VarSuper = ( LPUTF8 ) "super";
static const LPUTF8 VarThisContext = ( LPUTF8 ) "thisContext";

LPUTF8 s_restrictedSelectors[] =
	{
		( LPUTF8 ) "==", // Cannot be overridded or redefined at all
		( LPUTF8 ) "and:",
		( LPUTF8 ) "or:", // Compiler assumes receiver is a boolean, so can't be overridden/redefined
		( LPUTF8 ) "ifTrue:",
		( LPUTF8 ) "ifFalse:",
		( LPUTF8 ) "ifTrue:ifFalse:",
		( LPUTF8 ) "ifFalse:ifTrue:", // "ditto"
		( LPUTF8 ) "ifNil:",
		( LPUTF8 ) "ifNotNil:",
		( LPUTF8 ) "ifNil:ifNotNil:",
		( LPUTF8 ) "ifNotNil:ifNil:",
		( LPUTF8 ) "to:do:",
		( LPUTF8 ) "to:by:do:",	   // Compiler assumes that the receiver is a number, implementation is effectively fixed
		( LPUTF8 ) "timesRepeat:", // ditto
		( LPUTF8 ) "basicAt:",
		( LPUTF8 ) "basicAt:put:",
		( LPUTF8 ) "basicSize",
		( LPUTF8 ) "basicClass",
		( LPUTF8 ) "basicNew:", // Can't be redefined/overridden
		( LPUTF8 ) "yourself",

		// Although these are inlined, this is done only conditionally depending on whether the receiver
		// is a zero-arg literal block, therefore they can in fact be implemented in other objects than block
		// even if the implementation for blocks is fixed.
		//
		// "whileFalse", "whileFalse:",
		// "whileTrue", "whileTrue:",
		// "repeat",
};

#define NumRestrictedSelectors ( sizeof( s_restrictedSelectors ) / sizeof( LPUTF8 ) )

///////////////////////

LibCallType Compiler::callTypes[ 4 ] =
	{
		( LPUTF8 ) "stdcall:", DeclSpec::StdCall,
		( LPUTF8 ) "cdecl:", DeclSpec::CDecl,
		( LPUTF8 ) "thiscall:", DeclSpec::ThisCall,
		( LPUTF8 ) "fastcall:", DeclSpec::FastCall };

///////////////////////

Compiler::Compiler() : m_class( nullptr ),
					   m_codePointer( ip_t::zero ),
					   m_compiledMethodClass( nullptr ),
					   m_compilerObject( 0 ),
					   m_context( 0 ),
					   m_flags( CompilerFlags::Default ),
					   m_instVarsInitialized( false ),
					   m_isMutable( false ),
					   m_literalLimit( LITERAL_LIMIT ),
					   m_notifier( 0 ),
					   m_ok( true ),
					   m_oopWorkspacePools( nullptr ),
					   m_pCurrentScope( nullptr ),
					   m_primitiveIndex( 0 ),
					   m_selector(),
					   m_sendType( SendType::Other )
{
}

Compiler::~Compiler()
{
	// Free scopes
	{
		const size_t count = m_allScopes.size();
		for( size_t i = 0; i < count; i++ ) {
			LexicalScope* pScope = m_allScopes[ i ];
			delete pScope;
		}
	}

	// Free literal frame
	{
		for( LiteralMap::const_iterator it = m_literals.cbegin(); it != m_literals.cend(); it++ )
			VmApi::RemoveReference( ( *it ).first );
	}
}

///////////////////////
// Accessors

std::u8string Compiler::Selector() const
{
	return m_selector;
}

bool Compiler::Ok() const
{
	return m_ok;
}

size_t Compiler::LiteralCount() const
{
	return m_literals.size();
}

bool Compiler::IsInteractive() const
{
	return ( !!( m_flags & CompilerFlags::Interactive ) ) && !WantSyntaxCheckOnly();
}

bool Compiler::WantOptimize() const
{
	return !( m_flags & CompilerFlags::NoOptimize );
}

bool Compiler::WantTextMap() const
{
	return !!( m_flags & CompilerFlags::TextMap );
}

bool Compiler::WantTempsMap() const
{
	return !!( m_flags & CompilerFlags::TempsMap );
}

bool Compiler::WantDebugMethod() const
{
	return !!( m_flags & CompilerFlags::DebugMethod );
}

bool Compiler::WantSyntaxCheckOnly() const
{
	return !!( m_flags & CompilerFlags::SyntaxCheckOnly );
}

size_t Compiler::CodeSize() const
{
	return m_bytecodes.size();
}

ip_t Compiler::LastIp() const
{
	return static_cast<ip_t>( CodeSize() - 1 );
}

argcount_t Compiler::ArgumentCount() const
{
	return MethodScope()->ArgumentCount();
}

LexicalScope* Compiler::MethodScope() const
{
	_ASSERTE( !m_allScopes.empty() );
	return m_allScopes[ 0 ];
}

bool Compiler::IsInBlock() const
{
	return m_pCurrentScope->IsInBlock();
}

bool Compiler::IsInOptimizedBlock() const
{
	return m_pCurrentScope->IsOptimizedBlock();
}

//////////////////////////////////////////////////

inline void Compiler::SetFlagsAndText( CompilerFlags flags, LPUTF8 text, textpos_t offset )
{
	m_flags = flags;
	SetText( text, offset );
	NextToken();
}

void Compiler::PrepareToCompile( CompilerFlags flags, LPUTF8 compiletext, textpos_t offset, ObjectPtr aClass, Oop compiler, Oop notifier, ObjectPtr workspacePools, ObjectPtr compiledMethodClass, Oop context )
{
	// Prepare to compile methods for the given class.
	// This gets the list of instance variable names for this class
	// and all its super classes so we can find the indices later.

	m_compiledMethodClass = compiledMethodClass;
	_ASSERTE( aClass );
	m_class = aClass;
	_ASSERTE( notifier );
	m_notifier = notifier;
	_ASSERTE( compiler );
	m_compilerObject = compiler;

	m_context = context;

	SetFlagsAndText( flags, compiletext, offset );

	GetContext( workspacePools );
}

std::u8string Compiler::GetNameOfClass( Oop oopClass, bool recurse )
{
	if( !( VmApi::IsBehavior( oopClass ) ) ) {
		char szPrompt[ 256 ];
		::LoadStringA( ModuleInfo::Resources(), IDS_P_NOT_A_CLASS, szPrompt, sizeof( szPrompt ) - 1 );
		std::u8string actualClassName = recurse ? GetNameOfClass( ToOop( VmApi::FetchClassOf( oopClass ) ), false ) : u8"invalid object";
		char8_t buf[ 512 ];
		VERIFY( wsprintfA( (LPSTR) buf, szPrompt, actualClassName.c_str() ) >= 0 );
		return buf;
	} else {
		ObjectPtr oteClass = FromOop<ObjectPtr>( oopClass );
		if( VmApi::IsAMetaclass( oteClass ) ) {
			StMetaclass* meta = (StMetaclass*) GetObj( oteClass );
			ObjectPtr instClass = meta->instanceClass;
			std::u8string className = GetNameOfClass( ToOop( instClass ), false );
			className += ( LPUTF8 ) " class";
			return className;
		} else {
			_ASSERTE( VmApi::IsAClass( oteClass ) );
			StClass* cl = (StClass*) GetObj( oteClass );
			return GetString( cl->name );
		}
	}
}

ObjectPtr Compiler::CompileExpression( LPUTF8 compiletext, Oop compiler, Oop notifier, Oop contextOop, CompilerFlags flags, size_t& len, textpos_t exprStart )
{
	ObjectPtr classPointer = VmApi::FetchClassOf( contextOop );
	PrepareToCompile( flags, compiletext, exprStart, classPointer, compiler, notifier, Nil(), WellKnownObject( WellKnown::ClassCompiledExpression ), contextOop );
	ObjectPtr oteMethod;
	if( m_ok )
		oteMethod = ParseEvalExpression( LexToken::CloseParen );
	else
		oteMethod = Nil();

	len = ParsedLength();

	return oteMethod;
}

ObjectPtr Compiler::CompileForClassHelper( LPUTF8 compiletext, Oop compiler, Oop notifier, ObjectPtr aClass, CompilerFlags flags )
{
	bool wasDisabled = VmApi::DisableAsyncGc( true );
	ObjectPtr method = Nil();
	__try {
		if( !( flags & CompilerFlags::ScanOnly ) ) {
			PrepareToCompile( flags, compiletext, textpos_t::start, aClass, compiler, notifier, Nil(), WellKnownObject( WellKnown::ClassCompiledMethod ) );
			if( m_ok )
				// Do the compile
				method = ParseMethod();
		} else {
			while( !AtEnd() )
				NextToken();
		}
	} __finally {
		VmApi::DisableAsyncGc( wasDisabled );
	}
	return method;
}

ObjectPtr Compiler::CompileForEvaluationHelper( LPUTF8 compiletext, Oop compiler, Oop notifier, ObjectPtr aBehavior, ObjectPtr aWorkspacePool, CompilerFlags flags )
{
	bool wasDisabled = VmApi::DisableAsyncGc( true );
	ObjectPtr method = Nil();
	__try {
		PrepareToCompile( flags, compiletext, textpos_t::start, aBehavior, compiler, notifier, aWorkspacePool, WellKnownObject( WellKnown::ClassCompiledExpression ) );
		if( m_ok ) {
			method = ParseEvalExpression( LexToken::Eof );
			if( m_ok && ThisToken() != LexToken::Eof )
				CompileError( ParseError::NonsenseAtMethodEnd );
		}
	} __finally {
		VmApi::DisableAsyncGc( wasDisabled );
	}
	return method;
}

std::u8string Compiler::ClassName()
{
	return GetNameOfClass( ToOop( m_class ) );
}

///////////////////////////////////

inline OpCode Compiler::FindNameAsSpecialMessage( const std::u8string& name ) const
{
	// Returns true and an appropriate (index) if (name) is a
	// special message
	//

	for( uint8_t i = 0; i < NumSpecialSelectors; i++ ) {
		const ObjectPtr stringPointer = VmApi::SpecialSelector( i );
		_ASSERTE( VmApi::IsKindOf( ToOop( stringPointer ), WellKnownObject( WellKnown::ClassSymbol ) ) );
		LPUTF8 psz = (LPUTF8) FetchBytesOf( stringPointer );
		if( name == psz )
			return OpCode::ShortSpecialSend + i;
	}

	for( uint8_t i = 0; i < NumExSpecialSends; i++ ) {
		const ObjectPtr stringPointer = VmApi::ExSpecialSelector( i );
		if( stringPointer != Nil() ) {
			_ASSERTE( VmApi::IsKindOf( ToOop( stringPointer ), WellKnownObject( WellKnown::ClassSymbol ) ) );
			LPUTF8 psz = (LPUTF8) FetchBytesOf( stringPointer );
			if( name == psz )
				return OpCode::ShortSpecialSendEx + i;
		}
	}

	return static_cast<OpCode>( 0 );
}

inline size_t Compiler::FindNameAsInstanceVariable( const std::u8string& name ) const
{
	// Search for an instance variable if (name) and return true and its
	// (index) if one is found. We go through the list backwards for speed
	// rather than a necessity of scoping.
	//
	if( !m_instVarsInitialized )
		const_cast<Compiler*>( this )->GetInstVars();

	for( size_t i = m_instVars.size(); i > 0; i-- )
		if( name == m_instVars[ i - 1 ] )
			return i - 1;
	return -1;
}

TempVarRef* Compiler::AddTempRef( const std::u8string& strName, VarRefType refType, const TextRange& range, textpos_t expressionEnd )
{
	// Search for a temporary variable of (name) and return true and its
	// (index) if one is found. We MUST look through the list backwards to
	// get correct scoping.
	//
	LexicalScope* pScope = m_pCurrentScope;

	TempVarDecl* pDecl = pScope->FindTempDecl( strName );
	if( pDecl == nullptr )
		// Undeclared
		return nullptr;

	if( pDecl->IsReadOnly() && refType > VarRefType::Read ) {
		CompileError(
			TextRange( range.m_start, expressionEnd ),
			ParseError::AssignmentToArgument,
			ToOop( NewUtf8String( strName ) ) );
		return nullptr;
	}

	// Create a new usage ref and return it
	return pScope->AddTempRef( pDecl, refType, range );
}

StaticType Compiler::FindNameAsStatic( const std::u8string& name, ObjectPtr& oteStatic, bool autoDefine )
{
	// Finds the given name as a shared global or class variable or pool variable
	// and if it exists ensures that it is installed in the current literal frame.
	ObjectPtr nil = Nil();
	oteStatic = nil;

	Oop scope = ToOop( m_class == nil ? WellKnownObject( WellKnown::ClassUndefinedObject ) : m_class );
	ObjectPtr oteBinding = FromOop<ObjectPtr>( VmApi::PerformWith( scope, WellKnownObject( WellKnown::fullBindingForSymbol ),
															   ToOop( NewUtf8String( name ) ) ) );
	StVarObject* pools = nullptr;
	// Look in Workspace pools (if any) next
	if( oteBinding == nil && m_oopWorkspacePools != nil ) {
		pools = (StVarObject*) GetObj( m_oopWorkspacePools );
		const size_t poolsSize = FetchWordLengthOf( m_oopWorkspacePools );
		for( size_t i = 0; i < poolsSize; i++ ) {
			ObjectPtr pool = FromOop<ObjectPtr>( pools->fields[ i ] );
			if( pool != nil ) {
				oteBinding = FindDictVariable( pool, name );
				if( oteBinding != nil )
					break;
			}
		}
	}

	if( oteBinding == nil && autoDefine ) {
		if( IsCharUpperA( static_cast<char>( name[ 0 ] ) ) ) {
			if( IsInteractive() ) {
				char szPrompt[ 256 ];
				::LoadStringA( ModuleInfo::Resources(), IDP_AUTO_DEFINE_GLOBAL, szPrompt, sizeof( szPrompt ) - 1 );
				char* msg = new char[ strlen( szPrompt ) + name.size() + 32 ];
				::wsprintfA( msg, szPrompt, name.c_str() );
				char szCaption[ 256 ];
				::LoadStringA( ModuleInfo::Resources(), IDR_COMPILER, szCaption, sizeof( szCaption ) - 1 );
				int answer = ::MessageBoxA( nullptr, msg, szCaption, MB_YESNOCANCEL | MB_ICONQUESTION | MB_TASKMODAL );
				delete[] msg;

				switch( answer ) {
				case IDYES: {
					DictAtPut( WellKnownObject( WellKnown::SmalltalkDictionary ), name, ToOop( Nil() ) );
					oteBinding = FindDictVariable( WellKnownObject( WellKnown::SmalltalkDictionary ), name );
				} break;
				case IDCANCEL:
					return StaticType::Cancel;

				case IDNO:
				default:
					break;
				}
			}
		} else if( !WantSyntaxCheckOnly() && pools != nullptr ) {
			ObjectPtr pool = FromOop<ObjectPtr>( pools->fields[ 0 ] );
			if( pool != nil ) {
				DictAtPut( pool, name, ToOop( nil ) );
				oteBinding = FindDictVariable( pool, name );
			}
		}
	}

	if( oteBinding != nil ) {
		StaticType sharedType = VmApi::IsImmutable( ToOop( oteBinding ) ) ? StaticType::Constant : StaticType::Variable;
		oteStatic = oteBinding;
		return sharedType;
	} else
		return StaticType::NotFound;
}

//////////////////////////////////////////////////////////////

// Add a new temporary at the top of the temporaries stack
TempVarDecl* Compiler::AddTemporary( const std::u8string& name, const TextRange& range, bool isArg )
{
	TempVarDecl* pVar = nullptr;

	CheckTemporaryName( name, range, isArg );
	if( m_ok )
		pVar = DeclareTemp( name, range );

	return pVar;
}

TempVarDecl* Compiler::AddArgument( const std::u8string& name, const TextRange& range )
{
	TempVarDecl* pNewVar = AddTemporary( name, range, true );
	if( pNewVar == nullptr )
		return nullptr;

	m_pCurrentScope->ArgumentAdded( pNewVar );
	return pNewVar;
}

// Rename the temporary at location "temporary" to the name "newName"
void Compiler::RenameTemporary( tempcount_t temporary, LPUTF8 newName, const TextRange& range )
{
	CheckTemporaryName( newName, range, false );
	m_pCurrentScope->RenameTemporary( temporary, newName, range );
}

void Compiler::CheckTemporaryName( const std::u8string& name, const TextRange& range, bool isArg )
{
	if( strspn( (LPCSTR) name.c_str(), (LPCSTR) GENERATED_TEMP_START ) != 0 )
		return;

	if( IsPseudoVariable( name ) ) {
		CompileError( range, ParseError::RedefiningPseudoVar );
		return;
	}

	TempVarDecl* pDecl = m_pCurrentScope->FindTempDecl( name );
	if( pDecl && pDecl->Scope() == m_pCurrentScope ) {
		if( isArg ) {
			_ASSERTE( pDecl->IsArgument() );
			CompileError( range, ParseError::DuplicateArgName );
		} else
			CompileError( range, pDecl->IsArgument() ? ParseError::RedefiningArg : ParseError::DuplicateTempName );
	}

	if( IsInteractive() ) {
		if( pDecl )
			Warning( range, pDecl->IsArgument() ? ParseWarning::RedefiningArg : ParseWarning::RedefiningTemp );
		else if( FindNameAsInstanceVariable( name ) != -1 )
			Warning( range, ParseWarning::RedefiningInstVar );
		else {
			ObjectPtr oteStatic;
			if( FindNameAsStatic( name, oteStatic ) > StaticType::NotFound ) {
				VmApi::RemoveReference( ToOop( oteStatic ) );
				Warning( range, ParseWarning::RedefiningStatic );
			}
		}
	}
}

//////////////////////////////////////////////////

ip_t Compiler::GenByte( uint8_t value, Bytecode::Flags flags, LexicalScope* pScope )
{
	_ASSERTE( m_pCurrentScope != nullptr );
	InsertByte( m_codePointer, value, flags, pScope );
	ip_t ip = m_codePointer;
	m_codePointer++;
	return ip;
}

// Insert a data byte at the code pointer, returning the position at which
// the date byte was inserted.
ip_t Compiler::GenData( uint8_t value )
{
	return GenByte( value, Bytecode::Flags::IsData, nullptr );
}

void Compiler::UngenData( ip_t pos, LexicalScope* pScope )
{
#ifdef _DEBUG
	{
		Bytecode& bc = m_bytecodes[ pos ];
		_ASSERTE( bc.IsData() );
		_ASSERTE( !bc.IsJumpSource() );
	}
#endif
	m_bytecodes[ pos ].MakeNop( pScope );
}

// Insert an instruction at the code pointer, returning the position at which
// the instruction was inserted.
ip_t Compiler::GenInstruction( OpCode basic, uint8_t offset )
{
	_ASSERTE( offset == 0 || static_cast<unsigned>( basic + offset ) < FirstDoubleByteInstruction );
	_ASSERTE( m_pCurrentScope != nullptr );
	return GenByte( static_cast<uint8_t>( basic + offset ), Bytecode::Flags::IsOpCode, m_pCurrentScope );
}

ip_t Compiler::GenNop()
{
	return GenInstruction( OpCode::Nop );
}

ip_t Compiler::GenDup()
{
	return GenInstruction( OpCode::DuplicateStackTop );
}

ip_t Compiler::GenPopStack()
{
	return GenInstruction( OpCode::PopStackTop );
}

ip_t Compiler::GenStoreTemp( TempVarRef* pTemp )
{
	return GenTempRefInstruction( OpCode::LongStoreOuterTemp, pTemp );
}

// Insert an extended instruction at the code pointer, returning the position at which
// the instruction was inserted.
inline ip_t Compiler::GenInstructionExtended( OpCode basic, uint8_t extension )
{
	ip_t pos = GenInstruction( basic );
	GenData( extension );
	return pos;
}

// Insert an extended instruction at the code pointer, returning the position at which
// the instruction was inserted.
ip_t Compiler::GenLongInstruction( OpCode basic, uint16_t extension )
{
	// Generate a double extended instruction.
	//
	ip_t pos = GenInstruction( basic );
	GenData( extension & UINT8_MAX );
	GenData( extension >> 8 );
	return pos;
}

void Compiler::UngenInstruction( ip_t pos )
{
	Bytecode& bc = m_bytecodes[ pos ];
	_ASSERTE( bc.IsOpCode() );
	_ASSERTE( FindTextMapEntry( pos ) == m_textMaps.end() );

	// Marks the byte at pos as being unwanted by changing it to a Nop
	if( bc.IsJumpSource() ) {
		m_bytecodes[ bc.m_target ].RemoveJumpTo();
		bc.MakeNonJump();
	}

	const size_t len = bc.InstructionLength();
	// Nop-out the instruction (N.B. doesn't remove it!)
	bc.SetOpcode( OpCode::Nop );
	// Also nop-out any data bytes associated with the instruction
	for( size_t i = 1; i < len; i++ )
		UngenData( pos + i, bc.m_pScope );
}

// Opens up a space at pos in the code array
// Adjusts any jumps that occur over the boundary

void Compiler::InsertByte( ip_t pos, uint8_t value, Bytecode::Flags flags, LexicalScope* pScope )
{
	const ip_t codeSize = static_cast<ip_t>( CodeSize() );

	if( pos == codeSize ) {
		m_bytecodes.push_back( Bytecode( value, flags, pScope ) );
	} else {
		_ASSERTE( pos < codeSize );
		m_bytecodes.insert( m_bytecodes.begin() + static_cast<size_t>( pos ), Bytecode( value, flags, pScope ) );

		// New byte may become jump target
		// Adjust the jumps providing we are not appending to the end of the code.
		// Note use of <= because we have inserted an additional bytecode
		for( ip_t i = ip_t::zero; i <= codeSize; i++ ) {
			Bytecode& bc = m_bytecodes[ i ];
			if( bc.IsJumpSource() ) {
				_ASSERTE( static_cast<size_t>( bc.m_target ) < CodeSize() - 1 );

				// This is a jump. Does it cross the boundary?
				if( bc.m_target >= pos )
					bc.m_target++;
			}
		}

		// Adjust ip of any TextMaps
		const size_t textMapCount = m_textMaps.size();
		for( size_t i = 0; i < textMapCount; i++ ) {
			TextMap& textMap = m_textMaps[ i ];
			if( textMap.m_ip >= pos )
				textMap.m_ip++;
		}
	}
}

ip_t Compiler::GenPushTemp( TempVarRef* pTemp )
{
	return GenTempRefInstruction( OpCode::LongPushOuterTemp, pTemp );
}

inline ip_t Compiler::GenPushInstVar( uint8_t index )
{
	m_pCurrentScope->MarkNeedsSelf();

	// Push an instance variable
	return ( index < NumShortPushInstVars )
			   ? GenInstruction( OpCode::ShortPushInstVar, index )
			   : GenInstructionExtended( OpCode::PushInstVar, index );
}

inline void Compiler::GenPushStaticVariable( const std::u8string& strName, const TextRange& range )
{
	ObjectPtr oteStatic;
	switch( FindNameAsStatic( strName, oteStatic ) ) {
	case StaticType::Constant:
		GenPushStaticConstant( oteStatic, range );
		break;

	case StaticType::Variable:
		GenStatic( oteStatic, range );
		break;

	case StaticType::Cancel:
		m_ok = false;
		return;

	case StaticType::NotFound:
	default:
		CompileError( range, ParseError::Undeclared, ToOop( NewUtf8String( strName ) ) );
		return;
	}

	// Must remove this last as in the case of a PoolConstantsDictionary the Association is not state
	// and this will be the last ref.
	VmApi::RemoveReference( ToOop( oteStatic ) );
}

void Compiler::GenPushStaticConstant( ObjectPtr oteStatic, const TextRange& range )
{
	StVariableBinding& var = *(StVariableBinding*) GetObj( oteStatic );
	Oop literal = var.value;
	if( GenPushImmediate( literal, range ) ) {
		// We still want the variable added to the literal frame so that it can be used to accurately
		// identify references to the constant, but we put it at the end of the frame so it doesn't cause
		// unnecessarily lengthen the bytecodes required to reference literals from the code
		AddToFrame( ToOop( oteStatic ), range, LiteralType::ReferenceOnly );
	} else {
		// If it doesn't have an immediate form, may as well push just the variable binding:
		// - there is little perf difference in the indirection
		// - we need the variable for accurate reference searches, so storing just it saves the space required to
		// store references to both variable and value
		GenStatic( oteStatic, range );
	}
}

void Compiler::GenPushSelf()
{
	m_pCurrentScope->MarkNeedsSelf();
	GenInstruction( OpCode::ShortPushSelf );
}

void Compiler::GenPushVariable( const std::u8string& strName, const TextRange& range )
{
	if( strName == VarSelf ) {
		GenPushSelf();
		m_sendType = SendType::Self;
	} else if( strName == VarSuper && // Cannot supersend from class with no superclass
			   ( (StBehavior*) GetObj( m_class ) )->superclass != Nil() ) {
		// If name is "super" then we must set a flag to tell our expressions
		// that messages must be sent to superclass of self.
		//
		GenPushSelf();
		m_sendType = SendType::Super;
	} else if( strName == VarThisContext )
		GenInstruction( OpCode::PushActiveFrame );
	else {
		TempVarRef* pRef = AddTempRef( strName, VarRefType::Read, range, range.m_stop );

		if( pRef != nullptr )
			GenPushTemp( pRef );
		else {
			size_t index = FindNameAsInstanceVariable( strName );
			if( index != -1 ) {
				// Only 255 inst vars recognised, so index should not be > 255
				_ASSERTE( index < 256 );
				GenPushInstVar( static_cast<uint8_t>( index & 0xff ) );
			} else
				GenPushStaticVariable( strName, range );
		}
	}
}

void Compiler::GenInteger( int32_t val, const TextRange& range )
{
	// Generates code to push a small integer constant.
	if( val >= -1 && val <= 2 )
		GenInstruction( static_cast<OpCode>( ( static_cast<int>( OpCode::ShortPushZero ) + val ) & 0xff ) );
	else if( val >= _I8_MIN && val <= _I8_MAX )
		GenInstructionExtended( OpCode::PushImmediate, static_cast<uint8_t>( val ) );
	else if( val >= _I16_MIN && val <= _I16_MAX )
		GenLongInstruction( OpCode::LongPushImmediate, static_cast<uint16_t>( val ) );
	else if( val >= _I32_MIN && val <= _I32_MAX && IsIntegerValue( val ) ) {
		// Although the instruction has room for any 32-bit integer, values outside the SmallInteger
		// range (31 bits) aren't pushed this way, since they would have to be allocated each time,
		// rather than read from a constant in the literal frame.

		GenInstruction( OpCode::ExLongPushImmediate );
		GenData( val & UINT8_MAX );
		GenData( ( val >> 8 ) & UINT8_MAX );
		GenData( ( val >> 16 ) & UINT8_MAX );
		GenData( ( val >> 24 ) & UINT8_MAX );
	} else {
		GenLiteralConstant( VmApi::NewSignedInteger( val ), range );
	}
}

template <bool ignoreNops>
ip_t Compiler::PriorInstruction() const
{
	ip_t priorIndex = m_codePointer - 1;
	while( priorIndex >= ip_t::zero && ( m_bytecodes[ priorIndex ].IsData() || ( m_bytecodes[ priorIndex ].Opcode() == OpCode::Nop && ignoreNops ) ) )
		--priorIndex;
	return priorIndex;
}

bool Compiler::LastIsPushNil() const
{
	ip_t priorIndex = PriorInstruction<true>();
	if( priorIndex == ip_t::npos )
		return false;
	return m_bytecodes[ priorIndex ].Opcode() == OpCode::ShortPushNil;
}

// Answer whether the previous instruction is a push SmallInteger
// There are a number of possibilities
bool Compiler::LastIsPushSmallInteger( intptr_t& value ) const
{
	ip_t priorIndex = PriorInstruction<false>();
	if( priorIndex == ip_t::npos )
		return false;

	Oop literal = IsPushLiteral( priorIndex );
	if( IsIntegerObject( literal ) ) {
		value = IntegerValueOf( literal );
		return true;
	}

	return false;
}

Oop Compiler::LastIsPushNumber() const
{
	ip_t priorIndex = PriorInstruction<false>();
	if( priorIndex == ip_t::npos )
		return NULL;

	Oop literal = IsPushLiteral( priorIndex );
	if( literal == NULL )
		return NULL;

	if( IsIntegerObject( literal ) )
		return literal;
	else {
		Oop oopIsNumber = VmApi::Perform( literal, WellKnownObject( WellKnown::understandsArithmeticSymbol ) );
		return oopIsNumber == ToOop( WellKnownObject( WellKnown::True ) ) ? literal : NULL;
	}
}

Oop Compiler::IsPushLiteral( ip_t pos ) const
{
	auto opCode = m_bytecodes[ pos ].Opcode();

	switch( opCode ) {
	case OpCode::ShortPushMinusOne:
	case OpCode::ShortPushZero:
	case OpCode::ShortPushOne:
	case OpCode::ShortPushTwo:
		return IntegerObjectOf( static_cast<int>( opCode ) - static_cast<int>( OpCode::ShortPushZero ) );

	case OpCode::PushImmediate:
		return IntegerObjectOf( static_cast<int8_t>( m_bytecodes[ pos + 1 ].m_byte ) );

	case OpCode::LongPushImmediate:
		// The operand is little endian
		return IntegerObjectOf( static_cast<int16_t>( m_bytecodes[ pos + 1 ].m_byte | ( m_bytecodes[ pos + 2 ].m_byte << 8 ) ) );

	case OpCode::ExLongPushImmediate:
		return IntegerObjectOf( static_cast<int32_t>( ( m_bytecodes[ pos + ExLongPushImmediateInstructionSize - 1 ].m_byte ) << 24 | ( m_bytecodes[ pos + ExLongPushImmediateInstructionSize - 2 ].m_byte << 16 ) | ( m_bytecodes[ pos + ExLongPushImmediateInstructionSize - 3 ].m_byte << 8 ) | m_bytecodes[ pos + ExLongPushImmediateInstructionSize - 4 ].m_byte ) );

	case OpCode::PushConst:
		return m_literalFrame[ m_bytecodes[ pos + 1 ].m_byte ];

	case OpCode::ShortPushConst:
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 1 ):
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 2 ):
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 3 ):
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 4 ):
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 5 ):
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 6 ):
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 7 ):
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 8 ):
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 9 ):
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 10 ):
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 11 ):
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 12 ):
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 13 ):
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 14 ):
	case static_cast<OpCode>( static_cast<uint8_t>( OpCode::ShortPushConst ) + 15 ):
		return m_literalFrame[ m_bytecodes[ pos ].IndexOfShortPushConst() ];

	default:
		// If this assertion fires, then the above case may need updating to reflect the
		// change in the bytecode set, i.e. more or less ShortPushConst instructions
		_ASSERTE( !m_bytecodes[ pos ].IsShortPushConst() );
		break;
	}

	return NULL;
}

// N.B. Return value has an artificially increased ref. count.
// Remember this if storing as literal or whatever
Oop Compiler::NewNumber( LPUTF8 textvalue ) const // throws SE_VMCALLBACKUNWIND
{
	return VmApi::Perform( ToOop( NewAnsiString( textvalue ) ), WellKnownObject( WellKnown::asNumberSymbol ) );
}

Oop Compiler::GenNumber( LPUTF8 textvalue, const TextRange& range )
{
	// Generates code to push a large integer constant.
	// A redundant ref. count operation occurs here
	Oop numPointer = NewNumber( textvalue );
	GenNumber( numPointer, range );
	VmApi::RemoveReference( numPointer );
	return numPointer;
}

void Compiler::GenNumber( Oop numPointer, const TextRange& range )
{
	if( IsIntegerObject( numPointer ) )
		GenInteger( IntegerValueOf( numPointer ), range );
	else
		GenLiteralConstant( numPointer, range );
}

size_t Compiler::AddToFrameUnconditional( Oop object, const TextRange& errRange )
{
	// Adds (object) to the literal frame even if it is already there.
	// Returns the index to the object in the literal frame.
	//
	_ASSERTE( object );
	_ASSERTE( !IsIntegerObject( object ) || IntegerValueOf( object ) < INT16_MIN || IntegerValueOf( object ) > INT16_MAX || errRange.Span() <= 0 );
	_ASSERTE( !m_literals.contains( object ) || m_literals[ object ] == -1 );
	size_t index = m_literalFrame.size();
	if( index < m_literalLimit ) {
		m_literalFrame.push_back( object );
	} else {
		index = -1;
		CompileError( errRange, ParseError::TooManyLiterals, object );
	}

	return index;
}

size_t Compiler::AddToFrame( Oop object, const TextRange& errRange, LiteralType type )
{
	// Adds (object) to the literal frame if it is not already there.
	// Returns the index to the object in the literal frame.
	//
	LiteralMap::iterator it = m_literals.find( object );
	size_t index;
	if( it != m_literals.end() ) {
		index = ( *it ).second;
		if( type == LiteralType::Normal && index == static_cast<size_t>( -1 ) ) {
			// Need to insert previously reference only literal into the frame
			index = AddToFrameUnconditional( object, errRange );
			( *it ).second = index;
		}
	} else {
		// New literal

		if( type == LiteralType::Normal )
			index = AddToFrameUnconditional( object, errRange );
		else
			index = static_cast<size_t>( -1 );

		VmApi::AddReference( object );
		m_literals[ object ] = index;
	}
	return index;
}

size_t Compiler::AddStringToFrame( ObjectPtr stringPointer, const TextRange& range )
{
	// Adds (object) to the literal frame if it is not already there.
	// Returns the index to the object in the literal frame.
	//
	VmApi::AddReference( ToOop( stringPointer ) );
	ObjectPtr classPointer = VmApi::FetchClassOf( ToOop( stringPointer ) );
	LPUTF8 szValue = (LPUTF8) FetchBytesOf( stringPointer );

	for( LiteralMap::iterator it = m_literals.begin(); it != m_literals.end(); it++ ) {
		Oop literalPointer = ( *it ).first;
		_ASSERTE( literalPointer );

		if( ( VmApi::FetchClassOf( literalPointer ) == classPointer ) &&
			strcmp( (LPCSTR) FetchBytesOf( FromOop<ObjectPtr>( literalPointer ) ), (LPCSTR) szValue ) == 0 ) {
			// Found an equivalent string already among the literals

			size_t index = ( *it ).second;
			if( index == -1 ) {
				index = AddToFrameUnconditional( literalPointer, range );
				( *it ).second = index;
			}

			VmApi::RemoveReference( ToOop( stringPointer ) );
			return index;
		}
	}

	Oop oopString = ToOop( stringPointer );
	VmApi::MakeImmutable( oopString, true );
	size_t index = AddToFrame( oopString, range, LiteralType::Normal );
	VmApi::RemoveReference( ToOop( stringPointer ) );
	return index;
}

void Compiler::GenLiteralConstant( Oop object, const TextRange& range )
{
	VmApi::MakeImmutable( object, true );
	GenConstant( AddToFrame( object, range, LiteralType::Normal ) );
}

bool Compiler::GenPushImmediate( Oop objectPointer, const TextRange& range )
{
	// If possible use an immediate form (SmallIntegers, Characters, nil, true, false)

	if( IsIntegerObject( objectPointer ) ) {
		GenInteger( IntegerValueOf( objectPointer ), range );
	} else {
		if( objectPointer == ToOop( WellKnownObject( WellKnown::False ) ) )
			GenInstruction( OpCode::ShortPushFalse );
		else if( objectPointer == ToOop( WellKnownObject( WellKnown::True ) ) )
			GenInstruction( OpCode::ShortPushTrue );
		else if( objectPointer == ToOop( Nil() ) )
			GenInstruction( OpCode::ShortPushNil );
		else if( VmApi::IsKindOf( objectPointer, WellKnownObject( WellKnown::ClassCharacter ) ) ) {
			StVarObject* pChar = GetObj( FromOop<ObjectPtr>( objectPointer ) );
			Oop asciiValue = pChar->fields[ 0 ];
			_ASSERT( IsIntegerObject( asciiValue ) );
			char32_t codePoint = IntegerValueOf( asciiValue ) & UINT32_MAX;
			if( codePoint > 127 )
				return false;
			GenInstructionExtended( OpCode::PushChar, static_cast<uint8_t>( codePoint ) );
		} else {
			return false;
		}
	}
	return true;
}

void Compiler::GenPushConstant( Oop objectPointer, const TextRange& range )
{
	if( !GenPushImmediate( objectPointer, range ) ) {
		// Note that we may be pushing the value of a variable here, we don't want to mark it immutable
		GenConstant( AddToFrame( objectPointer, range, LiteralType::Normal ) );
	}
}

// Generates code to push a literal constant
void Compiler::GenConstant( size_t index )
{
	if( m_ok ) {
		// Generate the push
		if( index < NumShortPushConsts ) // In range of short instructions ?
			GenInstruction( OpCode::ShortPushConst, static_cast<uint8_t>( index ) );
		else if( index < 256 ) // In range of single extended instructions ?
		{
			GenInstructionExtended( OpCode::PushConst, static_cast<uint8_t>( index ) );
		} else {
			// Too many literals detected when adding to frame, so index should be in range
			if( index > UINT16_MAX )
				InternalError( __FILE__, __LINE__, ThisTokenRange(), "Literal index out of range %Iu", index );

			GenLongInstruction( OpCode::LongPushConst, static_cast<uint16_t>( index ) );
		}
	}
}

// Generates code to push a literal variable.
void Compiler::GenStatic( const ObjectPtr oteStatic, const TextRange& range )
{
	size_t index = AddToFrame( ToOop( oteStatic ), range, LiteralType::Normal );

	if( m_ok ) {
		// Index should be >=0 if no error detected
		_ASSERT( index != -1 );

		// Generate the push
		if( index < NumShortPushStatics ) // In range of short instructions ?
		{
			GenInstruction( OpCode::ShortPushStatic, static_cast<uint8_t>( index ) );
		} else if( index <= UINT8_MAX ) // In range of single extended instructions ?
		{
			GenInstructionExtended( OpCode::PushStatic, static_cast<uint8_t>( index ) );
		} else {
			// Too many literals detected when adding to frame, so index should be in range
			if( index > UINT16_MAX )
				InternalError( __FILE__, __LINE__, ThisTokenRange(), "Literal index out of range %Iu", index );
			GenLongInstruction( OpCode::LongPushStatic, static_cast<uint16_t>( index ) );
		}
	}
}

ip_t Compiler::GenReturn( OpCode retOp )
{
	BreakPoint();
	return GenInstruction( retOp );
}

ip_t Compiler::GenMessage( const std::u8string& pattern, argcount_t argCount, textpos_t messageStart )
{
	BreakPoint();
	// Generates code to send a message (pattern) with (argCount) arguments
	if( m_sendType != SendType::Super ) {
		// Look for special or arithmetic messages
		OpCode bytecode = FindNameAsSpecialMessage( pattern );
		if( bytecode != OpCode::Break )
			return GenInstruction( bytecode );
	}

	// It wasn't that simple so we'll need a literal
	// symbol in the frame.
	ObjectPtr oteSelector = InternSymbol( pattern );
	TextRange errRange = TextRange( messageStart, argCount == 0 ? ThisTokenRange().m_stop : LastTokenRange().m_stop );
	size_t symbolIndex = AddToFrame( ToOop( oteSelector ), errRange, LiteralType::Normal );
	if( symbolIndex == -1 )
		return ip_t::npos;

	if( m_sendType == SendType::Super ) {
		// Warn if supersends a message which is not implemented - be sure not to wrongly flag
		// recursive self send first time the method is compiled
		ObjectPtr superclass = ( (StBehavior*) GetObj( m_class ) )->superclass;
		if( IsInteractive() && !CanUnderstand( superclass, oteSelector ) ) {
			const Oop extras[] = { ToOop( oteSelector ), ToOop( VmApi::NewString( "super" ) ), ToOop( superclass ) };
			Warning( errRange, ParseWarning::MsgUnimplemented, extras );
		}
	} else {
		// Warn if self-sends a message which is not implemented
		if( m_sendType == SendType::Self && IsInteractive() && pattern != m_selector && !CanUnderstand( m_class, oteSelector ) ) {
			const Oop extras[] = { ToOop( oteSelector ), ToOop( VmApi::NewString( "self" ) ), ToOop( m_class ) };
			Warning( errRange, ParseWarning::MsgUnimplemented, extras );
		}

		// A short send may be possible (sends to super are always long as there is no short
		// version), but only if 0..2 args, and within literal index ranges

		switch( argCount ) {
		case 0:
			if( symbolIndex < NumShortSendsWithNoArgs )
				return GenInstruction( OpCode::ShortSendWithNoArgs, static_cast<uint8_t>( symbolIndex ) );
			break;
		case 1:
			if( symbolIndex < NumShortSendsWith1Arg )
				return GenInstruction( OpCode::ShortSendWith1Arg, static_cast<uint8_t>( symbolIndex ) );
			break;
		case 2:
			if( symbolIndex < NumShortSendsWith2Args )
				return GenInstruction( OpCode::ShortSendWith2Args, static_cast<uint8_t>( symbolIndex ) );
			break;
		default:
			// drop through
			break;
		}
	}

	ip_t sendIp;
	// Ok, so its got to be longwinded but how long
	if( symbolIndex <= SendXMaxLiteral && argCount <= SendXMaxArgs ) {
		// Single extended send (2 bytes) will do
		uint8_t part2 = static_cast<uint8_t>( ( argCount << SendXLiteralBits ) | ( symbolIndex & SendXMaxLiteral ) );
		OpCode code = m_sendType == SendType::Super ? OpCode::Supersend : OpCode::Send;
		sendIp = GenInstructionExtended( code, part2 );
	} else if( symbolIndex <= Send2XMaxLiteral && argCount <= Send2XMaxArgs ) {
		OpCode code = m_sendType == SendType::Super ? OpCode::LongSupersend : OpCode::LongSend;
		sendIp = GenInstructionExtended( code, static_cast<uint8_t>( argCount ) );
		GenData( static_cast<uint8_t>( symbolIndex ) );
	} else {
		// Need an extended send (3 or 4 bytes)
		if( argCount > Send3XMaxArgs ) {
			CompileError( errRange, ParseError::TooManyArgs );
			argCount = Send3XMaxArgs;
		}

		// Note that this test should never fire, since the literal limit will prevent the symbolIndex
		// ever exceeding the max literals supported by a send.
		if( symbolIndex > Send3XMaxLiteral ) {
			CompileError( errRange, ParseError::TooManyLiterals );
			symbolIndex = Send3XMaxLiteral;
		}

		OpCode code = m_sendType == SendType::Super ? OpCode::ExLongSupersend : OpCode::ExLongSend;
		sendIp = GenInstructionExtended( code, static_cast<uint8_t>( argCount ) );
		GenData( symbolIndex & UINT8_MAX );
		GenData( ( symbolIndex >> 8 ) & UINT8_MAX );
	}

	return sendIp;
}

// Basic generation of jump instruction for when target not yet known
ip_t Compiler::GenJumpInstruction( OpCode basic )
{
	// IT MUST be one of the long jump instructions
	_ASSERTE( basic == OpCode::LongJump || basic == OpCode::LongJumpIfTrue || basic == OpCode::LongJumpIfFalse || basic == OpCode::LongJumpIfNil || basic == OpCode::LongJumpIfNotNil );

	ip_t pos = GenInstruction( basic );
	GenData( 0 ); // Long jumps have two byte extension
	GenData( 0 );
	m_bytecodes[ pos ].m_target = ip_t::npos;
	// So that we know the target hasn't been set yet, we leave the jump flag turned off
	_ASSERTE( !m_bytecodes[ pos ].IsJumpSource() );
	return pos;
}

// N.B. Assumes no previously established jump target
inline void Compiler::SetJumpTarget( ip_t pos, ip_t target )
{
	_ASSERT( pos != target );
	_ASSERTE( static_cast<size_t>( target ) < CodeSize() );
	_ASSERTE( static_cast<size_t>( pos ) < CodeSize() - 2 );
	Bytecode& bytecode = m_bytecodes[ pos ];
	_ASSERTE( bytecode.IsOpCode() );
	_ASSERTE( bytecode.IsJumpInstruction() );

	bytecode.MakeJumpTo( target );
	// Mark the target location as being jumped to
	m_bytecodes[ target ].AddJumpTo();
}

ip_t Compiler::GenJump( OpCode basic, ip_t location )
{
	// Generate a first pass (long) jump instruction.
	// Make no attempt to shorten the instruction or to compute the real
	// offset. We store the ABSOLUTE jump target location
	// and this will be fixed up later along with the correct jump size.

	// If the jump is forwards then the location will be be three bytes further
	// because we're going to insert a 3 byte long jump instruction.
	if( location > m_codePointer )
		location += 3;

	ip_t pos = GenJumpInstruction( basic );

	_ASSERTE( m_bytecodes[ location ].IsOpCode() ); // Attempting to jump to a data item!

	SetJumpTarget( pos, location );
	return pos;
}

ip_t Compiler::GenStoreInstVar( uint8_t index )
{
	m_pCurrentScope->MarkNeedsSelf();
	return GenInstructionExtended( OpCode::StoreInstVar, index );
}

bool Compiler::IsPseudoVariable( const std::u8string& name ) const
{
	return name == VarSelf || name == VarSuper || name == VarThisContext;
}

ip_t Compiler::GenStore( const std::u8string& name, const TextRange& range, textpos_t assignmentEnd )
{
	TempVarRef* pRef = AddTempRef( name, VarRefType::Write, range, assignmentEnd );
	ip_t storeIp = ip_t::npos;
	if( pRef != nullptr ) {
		storeIp = GenStoreTemp( pRef );
	} else if( m_ok ) {
		size_t index = FindNameAsInstanceVariable( name );
		if( index != -1 ) {
			// Maximum of 255 inst vars recognised
			_ASSERTE( index <= UINT8_MAX );
			storeIp = GenStoreInstVar( static_cast<uint8_t>( index ) );
		} else
			storeIp = GenStaticStore( name, range, assignmentEnd );
	}
	return storeIp;
}

ip_t Compiler::GenStaticStore( const std::u8string& name, const TextRange& range, textpos_t assignmentEnd )
{
	ObjectPtr oteStatic;
	ip_t storeIp = ip_t::npos;
	switch( FindNameAsStatic( name, oteStatic, true ) ) {
	case StaticType::Constant:
		VmApi::RemoveReference( ToOop( oteStatic ) );
		CompileError(
			TextRange( range.m_start, assignmentEnd ),
			ParseError::AssignConstant,
			ToOop( NewUtf8String( name ) ) );
		break;

	case StaticType::Variable: {
		size_t index = AddToFrame( ToOop( oteStatic ), range, LiteralType::Normal );
		_ASSERTE( index <= UINT16_MAX );
		storeIp = index <= UINT8_MAX
					  ? GenInstructionExtended( OpCode::StoreStatic, static_cast<uint8_t>( index ) )
					  : GenLongInstruction( OpCode::LongStoreStatic, static_cast<uint16_t>( index ) );
		VmApi::RemoveReference( ToOop( oteStatic ) );
	} break;

	case StaticType::NotFound:
	default:
		if( IsPseudoVariable( name ) )
			CompileError(
				TextRange( range.m_start, assignmentEnd ),
				ParseError::AssignConstant,
				ToOop( NewAnsiString( name ) ) );
		else
			CompileError( range, ParseError::Undeclared );
		break;
	}

	return storeIp;
}

void Compiler::GenPopAndStoreTemp( TempVarRef* pRef )
{
	uint8_t depth = m_pCurrentScope->Depth();
	_ASSERTE( depth >= 0 && depth < 256 );
	ip_t pos = GenInstructionExtended( OpCode::LongStoreOuterTemp, static_cast<uint8_t>( depth ) );
	m_bytecodes[ pos ].m_pVarRef = pRef;
	// Placeholder for index, not yet known
	GenData( 0 );
	GenPopStack();
}

ObjectPtr Compiler::ParseMethod()
{
	// Method is outermost scope
	_ASSERTE( m_pCurrentScope == nullptr );
	_ASSERTE( m_allScopes.empty() );

	PushNewScope( textpos_t::start );

	ParseMessagePattern();
	if( ThisTokenIsBinary( '<' ) )
		ParsePrimitive();
	ParseTemporaries();

	if( m_ok )
		ParseStatements( LexToken::Eof );

	if( m_ok ) {
		ip_t last = PriorInstruction<false>();

		// If the method doesn't already end in a return, return the receiver.
		if( last == ip_t::npos || m_bytecodes[ last ].Opcode() != OpCode::ReturnMessageStackTop ) {
			if( last != ip_t::npos )
				GenPopStack();
			const ip_t returnIp = GenReturn( OpCode::ReturnSelf );
			// Generate text map entry with empty interval for the implicit return
			textpos_t textPos = ThisTokenRange().m_start;
			AddTextMap( returnIp, textPos, textPos - 1 );
		}

		if( !AtEnd() )
			CompileError( TextRange( LastTokenRange().m_stop, EndOfText() ), ParseError::NonsenseAtMethodEnd );
	}

	PopScope( EndOfText() );
	_ASSERTE( m_pCurrentScope == nullptr );
	return NewMethod();
}

ObjectPtr Compiler::ParseEvalExpression( LexToken closingToken )
{
	// Parse an expression for immediate evaluation.
	// We may be called from an evaluation in a workspace window or
	// perhaps from a previous compiler evaluating a constant expression.

	PushNewScope( textpos_t::start );

	// In either case we are always compiling "doit"
	m_selector = ( LPUTF8 ) "doIt";

	ParseTemporaries();

	if( m_ok )
		ParseStatements( closingToken );

	if( m_ok ) {
		if( CodeSize() == 0 )
			GenPushSelf();
		// Implicit return
		const ip_t returnIp = GenReturn( OpCode::ReturnMessageStackTop );
		// Generate empty text map entry for the implicit return - debugger may need to map from release to debug method
		const textpos_t textPos = ThisTokenRange().m_start;
		AddTextMap( returnIp, textPos, textPos - 1 );

		// We don't complain about junk at the end of the method as we do
		// ParseMethod() since when called from a compiler evaluating a constant
		// expression the trailing text is valid.
	}

	PopScope( EndOfText() );

	return NewMethod();
}

void Compiler::WarnIfRestrictedSelector( textpos_t start )
{
	if( !IsInteractive() )
		return;

	for( size_t i = 0; i < NumRestrictedSelectors; i++ )
		if( m_selector == s_restrictedSelectors[ i ] ) {
			Warning( TextRange( start, LastTokenRange().m_stop ), ParseWarning::RestrictedSelector );
			return;
		}
}

void Compiler::ParseMessagePattern()
{
	// Parse the message selector and arguments for this method.
	textpos_t start = ThisTokenRange().m_start;

	switch( ThisToken() ) {
	case LexToken::NilConst:
	case LexToken::TrueConst:
	case LexToken::FalseConst:
	case LexToken::NameConst:
		// Unary message pattern
		m_selector = ThisTokenText();
		NextToken();
		break;

	case LexToken::NameColon:
		// Keyword message pattern
		while( m_ok && ( ThisToken() == LexToken::NameColon ) ) {
			m_selector += ThisTokenText();
			NextToken();
			ParseArgument();
		}
		break;

	case LexToken::Binary:
		// Binary message pattern
		while( IsAnsiBinaryChar( PeekAtChar() ) )
			Step();
		m_selector = ThisTokenText();
		NextToken();
		ParseArgument();
		break;

	default:
		CompileError( ParseError::BadSelector );
		break;
	};

	WarnIfRestrictedSelector( start );
}

void Compiler::ParseArgument()
{
	// Parse an argument name and add it to the
	// array of arguments.
	//
	if( ThisToken() == LexToken::NameConst ) {
		// Get argument name
		AddArgument( ThisTokenText(), ThisTokenRange() );
		NextToken();
	} else
		CompileError( ParseError::ExpectVariable );
}

// Parse a block of temporaries between delimiters. Answer the number parsed.
tempcount_t Compiler::ParseTemporaries()
{
	tempcount_t nTempsAdded = 0;
	if( m_ok && ThisTokenIsBinary( TEMPS_DELIMITER ) ) {
		textpos_t start = ThisTokenRange().m_start;

		while( m_ok && NextToken() == LexToken::NameConst ) {
			AddTemporary( ThisTokenText(), ThisTokenRange(), false );
			nTempsAdded++;
		}
		if( ThisTokenIsBinary( TEMPS_DELIMITER ) )
			NextToken();
		else if( m_ok )
			CompileError( TextRange( start, ThisTokenRange().m_start - 1 ), ParseError::TempListNotClosed );
	}
	return nTempsAdded;
}

size_t Compiler::ParseStatements( LexToken closingToken, bool popResults )
{
	if( !m_ok || ThisToken() == closingToken || AtEnd() )
		return 0;

	// TEMPORARY: This nop may later be used as an insertion point for copying arguments from the
	// stack into env temps. The reason for having a Nop is to avoid any jump target confusion,
	// since when inserting an instruction the old instruction is shuffled down and the inserted
	// instruction becomes the jump target.
	GenNop();

	size_t count = 0;
	while( m_ok ) {
		textpos_t statementStart = ThisTokenRange().m_start;
		ParseStatement();
		bool foundPeriod = false;
		if( ThisToken() == LexToken::CloseStatement ) {
			// Statements are to be concatenated and previous
			// result ignored (except for brace arrays)
			foundPeriod = true;
			NextToken();
		}

		count++;

		if( ThisToken() == closingToken )
			break;
		else if( AtEnd() )
			break;

		if( m_ok && !foundPeriod )
			CompileError( TextRange( statementStart, LastTokenRange().m_stop ), ParseError::UnterminatedStatement );

		if( popResults )
			GenPopStack();
	}

	return count;
}

// ParseBlockStatements() differs from ParseStatements() in the empty block
// test and different valid terminators
void Compiler::ParseBlockStatements()
{
	_ASSERTE( IsInOptimizedBlock() || IsInBlock() );

	if( ThisToken() == LexToken::CloseSquare ) {
		// We're compiling a block but it's empty.
		// This returns a nil
		GenInstruction( OpCode::ShortPushNil );
		m_pCurrentScope->BeEmptyBlock();
	} else {
		if( AtEnd() || ThisToken() == LexToken::CloseParen )
			return;

		ip_t start = m_codePointer;
		while( m_ok ) {
			textpos_t statementStart = ThisTokenRange().m_start;
			ParseStatement();
			bool foundClosing = false;
			if( ThisToken() == LexToken::CloseStatement ) {
				// Statements are to be concatenated and previous
				// result ignored.
				NextToken();
				foundClosing = true;
			}

			if( ThisTokenIsClosing() ) {
				// Some other closing character so we break but
				// leaving result on stack
				break;
			}

			if( m_ok && !foundClosing )
				CompileError( TextRange( statementStart, LastTokenRange().m_stop ), ParseError::UnterminatedStatement );
			GenPopStack();
		}
		// If the block contains only one real instruction, and that is Push Nil, then the block is effectively empty
		if( m_ok && m_bytecodes[ start ].Opcode() == OpCode::ShortPushNil && PriorInstruction<true>() == start )
			m_pCurrentScope->BeEmptyBlock();
	}
}

ip_t Compiler::GenFarReturn()
{
	_ASSERTE( IsInBlock() );
	// It is easiest to set the far return mark later, when patching up the blocks. That
	// way it is based on whether a FarReturn instruction actually exists in the instruction
	// stream, rather than attemping to keep the flags in sync as the optimized blocks are
	// inlined, etc.
	// m_pCurrentScope->MarkFarReturner();
	return GenReturn( OpCode::FarReturn );
}

void Compiler::ParseStatement()
{
	if( ThisTokenIsReturn() ) {
		textpos_t textPosition = ThisTokenRange().m_start;
		NextToken();
		ParseExpression();
		if( m_ok ) {
			const ip_t returnIp = IsInBlock() ? GenFarReturn() : GenReturn( OpCode::ReturnMessageStackTop );
			AddTextMap( returnIp, textPosition, LastTokenRange().m_stop );
		}
	} else
		ParseExpression();
}

inline void Compiler::ParseAssignment( const std::u8string& lvalueName, const TextRange& range )
{
	// Assignment must be to temporary (not argument though), instance variable or
	// a shared variable.
	ParseExpression();
	BreakPoint();
	textpos_t expressionEnd = LastTokenRange().m_stop;
	ip_t storeIp = GenStore( lvalueName, range, expressionEnd );
	AddTextMap( storeIp, range.m_start, expressionEnd );
}

void Compiler::ParseExpression()
{
	// Stack the last expression type
	SendType lastSend = m_sendType;
	m_sendType = SendType::Other;

	// We may need to know the mark of the current expression
	ip_t exprMark = m_codePointer;
	TextRange tokenRange = ThisTokenRange();

	if( ThisToken() == LexToken::NameConst ) {
		// Possibly assignment
		std::u8string name = ThisTokenText();
		NextToken();
		if( ThisTokenIsAssignment() ) {
			// This is an assignment
			NextToken();
			ParseAssignment( name, tokenRange );
		} else {
			GenPushVariable( name, tokenRange );
			if( m_ok )
				ParseContinuation( exprMark, tokenRange.m_start );
		}
	} else {
		ParseTerm( tokenRange.m_start );
		if( m_ok )
			ParseContinuation( exprMark, tokenRange.m_start );
	}

	// Restore the last expression type
	m_sendType = lastSend;
}

void Compiler::ParseBinaryTerm( textpos_t textPosition )
{
	LPUTF8 szTok = ThisTokenText();
	if( strlen( (LPCSTR) szTok ) != 1 ) {
		CompileError( ParseError::InvalExprStart );
		return;
	}

	switch( *szTok ) {
	case '(': {
		// Nested expression
		textpos_t nExprStart = ThisTokenRange().m_start;

		NextToken();
		ParseExpression();
		if( m_ok ) {
			if( ThisToken() == LexToken::CloseParen )
				NextToken();
			else
				CompileError( TextRange( nExprStart, LastTokenRange().m_stop ), ParseError::ParenNotClosed );
		}
	} break;

	case '[':
		ParseBlock( textPosition );
		break;

	case '{':
		ParseBraceArray( textPosition );
		break;

	default:
		CompileError( ParseError::InvalExprStart );
		break;
	};
}

void Compiler::ParseBraceArray( textpos_t textPosition )
{
	NextToken();

	size_t count = ParseStatements( LexToken::CloseBrace, false );

	if( m_ok ) {
		GenPushStaticVariable( ( LPUTF8 ) "Smalltalk.Array", TextRange( textPosition, textPosition ) );
		GenInteger( static_cast<int32_t>( count ), ThisTokenRange() );
		GenMessage( ( LPUTF8 ) "newFromStack:", 1, textPosition );
	}

	if( ThisToken() == LexToken::CloseBrace )
		NextToken();
	else if( m_ok )
		CompileError( TextRange( textPosition, ThisTokenRange().m_stop ), ParseError::BraceNotClosed );
}

void Compiler::ParseTerm( textpos_t textPosition )
{
	LexToken tokenType = ThisToken();

	switch( tokenType ) {
	case LexToken::NameConst:
		GenPushVariable( ThisTokenText(), ThisTokenRange() );
		NextToken();
		break;

	case LexToken::SmallIntegerConst:
		GenInteger( ThisTokenInteger(), ThisTokenRange() );
		NextToken();
		break;

	case LexToken::LargeIntegerConst:
	case LexToken::ScaledDecimalConst: {
		GenNumber( ThisTokenText(), ThisTokenRange() );
		NextToken();
	} break;

	case LexToken::FloatingConst:
		GenLiteralConstant( ToOop( VmApi::NewFloat( ThisTokenFloat() ) ), ThisTokenRange() );
		NextToken();
		break;

	case LexToken::CharConst: {
		int32_t codePoint = ThisTokenInteger();
		if( __isascii( codePoint ) ) {
			// We only generate the PushChar instruction for ASCII code points
			GenInstructionExtended( OpCode::PushChar, static_cast<uint8_t>( codePoint ) );
		} else {
			GenLiteralConstant( ToOop( VmApi::NewCharacter( static_cast<char32_t>( codePoint ) ) ), ThisTokenRange() );
		}
		NextToken();
	} break;

	case LexToken::SymbolConst:
		GenConstant( AddToFrame( ToOop( InternSymbol( ThisTokenText() ) ), ThisTokenRange(), LiteralType::Normal ) );
		NextToken();
		break;

	case LexToken::TrueConst:
		GenInstruction( OpCode::ShortPushTrue );
		NextToken();
		break;

	case LexToken::FalseConst:
		GenInstruction( OpCode::ShortPushFalse );
		NextToken();
		break;

	case LexToken::NilConst:
		GenInstruction( OpCode::ShortPushNil );
		NextToken();
		break;

	case LexToken::AnsiStringConst: {
		LPUTF8 szLiteral = ThisTokenText();
		ObjectPtr oteString = *szLiteral
							 ? NewAnsiString( szLiteral )
							 : WellKnownObject( WellKnown::EmptyString );
		GenConstant( AddStringToFrame( oteString, ThisTokenRange() ) );
		NextToken();
	} break;

	case LexToken::Utf8StringConst: {
		LPUTF8 szLiteral = ThisTokenText();
		ObjectPtr oteString = *szLiteral
							 ? NewUtf8String( szLiteral )
							 : WellKnownObject( WellKnown::EmptyString );
		GenConstant( AddStringToFrame( oteString, ThisTokenRange() ) );
		NextToken();
	} break;

	case LexToken::ExprConstBegin: {
		textpos_t start = ThisTokenRange().m_start;
		Oop literal = ParseConstExpression();
		if( m_ok )
			GenPushConstant( literal, TextRange( start, LastTokenRange().m_stop ) );
		VmApi::RemoveReference( literal );
		NextToken();
	} break;

	case LexToken::ArrayBegin: {
		textpos_t start = ThisTokenRange().m_start;
		ObjectPtr array = ParseArray();
		if( m_ok )
			GenLiteralConstant( ToOop( array ), TextRange( start, LastTokenRange().m_stop ) );
	} break;

	case LexToken::ByteArrayBegin: {
		textpos_t start = ThisTokenRange().m_start;
		ObjectPtr array = ParseByteArray();
		if( m_ok )
			GenLiteralConstant( ToOop( array ), TextRange( start, LastTokenRange().m_stop ) );
	} break;

	case LexToken::Binary:
		ParseBinaryTerm( textPosition );
		break;

	default:
		CompileError( ParseError::InvalExprStart );
		break;
	};
}

void Compiler::ParseContinuation( ip_t exprMark, textpos_t textPosition )
{
	ip_t continuationPointer = ParseKeyContinuation( exprMark, textPosition );
	ip_t currentPos = m_codePointer;
	m_codePointer = continuationPointer;
	GenDup();
	_ASSERTE( LengthOfByteCode( OpCode::DuplicateStackTop ) == 1 );
	m_codePointer = currentPos + 1;

	while( m_ok && ThisToken() == LexToken::Cascade ) {
		LexToken tok = NextToken();
		textpos_t continueTextPosition = ThisTokenRange().m_start;
		continuationPointer = GenInstruction( OpCode::PopDup );
		switch( tok ) {
		case LexToken::NameConst:
		case LexToken::Binary:
		case LexToken::NameColon:
			ParseKeyContinuation( exprMark, continueTextPosition );
			break;
		default:
			CompileError( ParseError::ExpectMessage );
			break;
		}
	}

	// At this point there will be one extra DuplicateStackTop
	// instruction in the code stream which can be removed.
	if( m_bytecodes[ continuationPointer ].Opcode() == OpCode::PopDup ) {
		m_bytecodes[ continuationPointer ].SetOpcode( OpCode::PopStackTop );
	} else {
		_ASSERT( m_bytecodes[ continuationPointer ].Opcode() == OpCode::DuplicateStackTop );
		UngenInstruction( continuationPointer );
	}
}

ip_t Compiler::ParseKeyContinuation( ip_t exprMark, textpos_t textPosition )
{
	ip_t continuationPointer = ParseBinaryContinuation( exprMark, textPosition );
	if( ThisToken() != LexToken::NameColon ) {
		if( m_sendType == SendType::Super )
			CompileError( ParseError::ExpectMessage );
		return continuationPointer;
	}

	size_t argumentCount = 1;
	bool specialCase = false;

	continuationPointer = m_codePointer;

	std::u8string strPattern = ThisTokenText();
	TextRange range = ThisTokenRange();
	TextRange receiverRange = TextRange( textPosition, LastTokenRange().m_stop );
	NextToken();

	// There are some special cases to deal with optimized
	// blocks for conditions and loops
	//
	if( strPattern == ( LPUTF8 ) "whileTrue:" ) {
		specialCase = ParseWhileLoopBlock<true>( exprMark, range, receiverRange );
	} else if( strPattern == ( LPUTF8 ) "whileFalse:" ) {
		specialCase = ParseWhileLoopBlock<false>( exprMark, range, receiverRange );
	} else if( strPattern == ( LPUTF8 ) "ifTrue:" ) {
		if( ParseIfTrue( range ) )
			specialCase = true;
	} else if( strPattern == ( LPUTF8 ) "ifFalse:" ) {
		if( ParseIfFalse( range ) )
			specialCase = true;
	} else if( strPattern == ( LPUTF8 ) "and:" ) {
		if( ParseAndCondition( range ) )
			specialCase = true;
	} else if( strPattern == ( LPUTF8 ) "or:" ) {
		if( ParseOrCondition( range ) )
			specialCase = true;
	} else if( strPattern == ( LPUTF8 ) "ifNil:" ) {
		if( ParseIfNil( range, textPosition ) )
			specialCase = true;
	} else if( strPattern == ( LPUTF8 ) "ifNotNil:" ) {
		if( ParseIfNotNil( range, textPosition ) )
			specialCase = true;
	} else if( strPattern == ( LPUTF8 ) "timesRepeat:" ) {
		if( ParseTimesRepeatLoop( range, textPosition ) ) {
			// AddTextMap(textPosition);
			specialCase = true;
		}
	}

	if( !specialCase ) {
		// For to:[by:]do: optimization. Messy...
		ip_t toPointer = ip_t::zero;
		ip_t byPointer = ip_t::zero;
		while( m_ok ) {
			// Otherwise just handle normally
			SendType lastSend = m_sendType;
			m_sendType = SendType::Other;

			// to:[by:]do: interface
			if( strPattern == ( LPUTF8 ) "to:" )
				toPointer = m_codePointer;
			else if( strPattern == ( LPUTF8 ) "to:by:" )
				byPointer = m_codePointer;
			else if( strPattern == ( LPUTF8 ) "to:do:" ) {
				if( ParseToDoBlock( textPosition, toPointer ) ) {
					specialCase = true; // Made up our mind this time
					m_sendType = lastSend;
					break;
				}
			} else if( strPattern == ( LPUTF8 ) "to:by:do:" ) {
				if( ParseToByDoBlock( textPosition, toPointer, byPointer ) ) {
					specialCase = true; // Made up our mind this time
					m_sendType = lastSend;
					break;
				}
			}

			ip_t newExprMark = m_codePointer;
			textpos_t newTextPosition = ThisTokenRange().m_start;
			ParseTerm( newTextPosition );
			ParseBinaryContinuation( newExprMark, newTextPosition );
			m_sendType = lastSend;
			if( ThisToken() == LexToken::NameColon ) {
				strPattern += ThisTokenText();
				argumentCount++;
				NextToken();
			} else
				break;
		}

		if( !specialCase ) {
			ip_t sendIp = GenMessage( strPattern, argumentCount, textPosition );
			AddTextMap( sendIp, textPosition, LastTokenRange().m_stop );
		}
	}

	return continuationPointer;
}

void Compiler::MaybePatchNegativeNumber()
{
	if( ThisTokenIsNumber() && ThisTokenText()[ 0 ] == '-' ) {
		StepBack( strlen( (LPCSTR) ThisTokenText() ) - 1 );
		SetThisToken( LexToken::Binary );
		_ASSERTE( ThisTokenIsBinary( '-' ) );
	}
}

ip_t Compiler::ParseBinaryContinuation( ip_t exprMark, textpos_t textPosition )
{
	ip_t continuationPointer = ParseUnaryContinuation( exprMark, textPosition );
	MaybePatchNegativeNumber();
	while( m_ok && ( ThisToken() == LexToken::Binary ) ) {
		continuationPointer = m_codePointer;
		uint8_t ch;
		while( IsAnsiBinaryChar( ( ch = PeekAtChar() ) ) )
			if( ch == '-' && IsDigit( PeekAtChar( 1 ) ) )
				break;
			else
				Step();
		std::u8string pattern = ThisTokenText();

		NextToken();

		SendType lastSend = m_sendType;
		m_sendType = SendType::Other;
		ip_t newExprMark = m_codePointer;
		textpos_t newTextPosition = ThisTokenRange().m_start;
		ParseTerm( newTextPosition );
		ParseUnaryContinuation( newExprMark, newTextPosition );
		if( m_sendType == SendType::Super )
			CompileError( ParseError::ExpectMessage );
		m_sendType = lastSend;
		MaybePatchNegativeNumber();

		// TODO: See if m_sendsToSuper can be reset inside GenMessage
		ip_t sendIp = GenMessage( pattern, 1, textPosition );
		AddTextMap( sendIp, textPosition, LastTokenRange().m_stop );
		m_sendType = SendType::Other;
	}
	return continuationPointer;
}

void Compiler::MaybePatchLiteralMessage()
{
	switch( ThisToken() ) {
	case LexToken::NilConst:
	case LexToken::FalseConst:
	case LexToken::TrueConst:
		SetThisToken( LexToken::NameConst );
		break;
	default:
		break;
	}
}

ip_t Compiler::ParseUnaryContinuation( ip_t exprMark, textpos_t textPosition )
{
	ip_t continuationPointer = m_codePointer;
	MaybePatchLiteralMessage();
	while( m_ok && ( ThisToken() == LexToken::NameConst ) ) {
		bool isSpecialCase = false;
		continuationPointer = m_codePointer;

		std::u8string strToken = ThisTokenText();
		// Check for some optimizations
		if( strToken == ( LPUTF8 ) "whileTrue" ) {
			if( ParseWhileLoop<true>( exprMark, TextRange( textPosition, LastTokenRange().m_stop ) ) )
				isSpecialCase = true;
		} else if( strToken == ( LPUTF8 ) "whileFalse" ) {
			if( ParseWhileLoop<false>( exprMark, TextRange( textPosition, LastTokenRange().m_stop ) ) )
				isSpecialCase = true;
		} else if( strToken == ( LPUTF8 ) "repeat" ) {
			if( ParseRepeatLoop( exprMark, TextRange( textPosition, LastTokenRange().m_stop ) ) )
				isSpecialCase = true;
		} else if( strToken == ( LPUTF8 ) "yourself" && !( m_flags & CompilerFlags::SendYourself ) ) {
			AddSymbolToFrame( ThisTokenText(), ThisTokenRange(), LiteralType::ReferenceOnly );
			// We don't send yourself, since it is a Nop
			isSpecialCase = true;
		}

		if( !isSpecialCase ) {
			ip_t sendIp = GenMessage( ThisTokenText(), 0, textPosition );
			AddTextMap( sendIp, textPosition, ThisTokenRange().m_stop );
		}

		m_sendType = SendType::Other;
		NextToken();
		MaybePatchLiteralMessage();
	}
	return continuationPointer;
}

void Compiler::ParsePrimitive()
{
	LexToken next = NextToken();
	std::u8string strToken = ThisTokenText();

	// Declare the implicit _failureCode temporary - this will always be the first temp of the method after the arguments
	TempVarDecl* pErrorCodeDecl = AddTemporary( ( LPUTF8 ) "_failureCode", ThisTokenRange(), false );
	TempVarRef* pErrorTempRef = m_pCurrentScope->AddTempRef( pErrorCodeDecl, VarRefType::Write, ThisTokenRange() );
	// Implicitly written to by the primitive itself, but is then read-only and cannot be assigned
	pErrorCodeDecl->BeReadOnly();

	if( next == LexToken::NameColon ) {
		if( strToken == ( LPUTF8 ) "primitive:" ) {
			if( NextToken() != LexToken::SmallIntegerConst )
				CompileError( ParseError::ExpectPrimIdx );
			else {
				m_primitiveIndex = static_cast<uintptr_t>( ThisTokenInteger() );
				if( m_primitiveIndex > PRIMITIVE_MAX && !( m_flags & CompilerFlags::Boot ) )
					CompileError( ThisTokenRange(), ParseError::BadPrimIdx );

				next = NextToken();
				if( next == LexToken::NameColon && std::u8string( ThisTokenText() ) == ( LPUTF8 ) "error:" ) {
					if( NextToken() == LexToken::NameConst ) {
						// Rename the _failureCode temporary
						std::u8string errorCodeName = ThisTokenText();
						CheckTemporaryName( errorCodeName, ThisTokenRange(), false );
						pErrorCodeDecl->SetName( errorCodeName );
						pErrorCodeDecl->SetRange( ThisTokenRange() );
						NextToken();
					} else
						CompileError( ThisTokenRange(), ParseError::ExpectVariable );
				}

				if( ThisTokenIsBinary( '>' ) )
					NextToken();
				else
					CompileError( ParseError::ExpectCloseTag );
			}
			return;
		} else {
			LibCallType* callType = ParseCallingConvention( strToken );
			if( callType ) {
				ParseLibCall( callType->nCallType, PrimitiveIndex::LibCall );
				return;
			}
		}
	} else if( next == LexToken::NameConst ) {
		if( strToken == ( LPUTF8 ) "virtual" ) {
			if( NextToken() == LexToken::NameColon ) {
				LibCallType* callType = ParseCallingConvention( ThisTokenText() );
				if( callType ) {
					ParseVirtualCall( callType->nCallType );
					return;
				}
			}
		} else if( strToken == ( LPUTF8 ) "overlap" ) {
			if( NextToken() == LexToken::NameColon ) {
				LibCallType* callType = ParseCallingConvention( ThisTokenText() );
				if( callType ) {
					ParseLibCall( callType->nCallType, PrimitiveIndex::AsyncLibCall );
					return;
				}
			}
		} else if( strToken == ( LPUTF8 ) "mutable" ) {
			NextToken();
			if( ThisTokenIsBinary( '>' ) ) {
				NextToken();
				this->m_isMutable = true;
			} else {
				CompileError( ParseError::ExpectCloseTag );
			}
			return;
		}
	}

	CompileError( ParseError::BadPrimCallType );
}

LibCallType* Compiler::ParseCallingConvention( const std::u8string& strToken )
{
	for( size_t i = 0; i < static_cast<size_t>( DeclSpec::NumCallConventions ); i++ )
		if( strToken == callTypes[ i ].szCallType ) {
			m_literalLimit = 256; // Literal limit is reduced because only byte available in descriptor
			return &callTypes[ i ];
		}

	return 0;
}

argcount_t Compiler::ParseExtCallArgs( TypeDescriptor args[] )
{
	argcount_t argcount = 0;
	NextToken();
	textpos_t nArgsStart = ThisTokenRange().m_start;

	while( m_ok && !ThisTokenIsBinary( '>' ) && !AtEnd() ) {
		TextRange typeRange = ThisTokenRange();
		ParseExtCallArgument( args[ argcount ] );
		if( m_ok ) {
			if( args[ argcount ].type != ArgType::Void )
				argcount++;
			else
				CompileError( typeRange, ParseError::ArgTypeCannotBeVoid );
		}
	}

	if( m_ok ) {
		if( argcount < ArgumentCount() )
			CompileError( TextRange( nArgsStart, LastTokenRange().m_stop ), ParseError::InsufficientArgTypes );
		else if( argcount > ArgumentCount() )
			CompileError( TextRange( nArgsStart, LastTokenRange().m_stop ), ParseError::TooManyArgTypes );
	}

	if( m_ok ) {
		if( ThisTokenIsBinary( '>' ) )
			NextToken();
		else
			CompileError( ParseError::ExpectCloseTag );
	}

	return argcount;
}

void Compiler::ParseVirtualCall( DeclSpec decl )
{
	// Parse a C++ virtual function call
	_ASSERTE( LiteralCount() == 0 );
	_ASSERTE( m_literalLimit <= 256 );

	NextToken();

	TypeDescriptor args[ ARG_LIMIT ];
	TextRange retTypeRange = ThisTokenRange();
	ParseExtCallArgument( args[ 0 ] );
	if( !m_ok )
		return;

	// Temporary bodge until VM call prim can handle variant return type correctly
	if( args[ 0 ].type == ArgType::Variant ) {
		args[ 0 ].type = ArgType::Struct;

		// Because VARIANT is not in the base image, cannot be used as a return type
		// until ActiveX Automation Package has been loaded
		ObjectPtr structClass = WellKnownObject( WellKnown::ClassVARIANT );
		if( structClass == Nil() ) {
			CompileError( retTypeRange, ParseError::UndefinedClass );
			return;
		}

		args[ 0 ].parm = ToOop( structClass );
	}

	m_primitiveIndex = static_cast<uintptr_t>( PrimitiveIndex::VirtualCall );
	m_compiledMethodClass = WellKnownObject( WellKnown::ClassExternalMethod );

	argcount_t argcount;
	intptr_t vfnIndex;

	if( ThisToken() != LexToken::SmallIntegerConst )
		CompileError( ParseError::ExpectVfn );
	else {
		// Virtual function number
		vfnIndex = ThisTokenInteger();
		if( vfnIndex < 1 || vfnIndex > 1024 )
			CompileError( ParseError::BadVfn );

		// Implicit arg for this pointer (the receiver)
		args[ 1 ].type = ArgType::lpVoid;
		args[ 1 ].parm = 0;

		// Now create an array of argument types
		argcount = ParseExtCallArgs( args + 2 ) + 1;

		if( m_ok ) {
			ExternalMethodDescriptor& argsEtc = BuildDescriptorLiteral( args, argcount, decl, ( LPUTF8 ) "" );
			argsEtc.proc = static_cast<uint32_t>( ( vfnIndex - 1 ) * sizeof( uint32_t ) );
		}
	}
}

// A structure result of 1, 2 or 4 bytes is compiled as Struct32, and one of 8
// as Struct64: x64 returns them in RAX. Any other is returned in memory
// (Struct). The external call primitives apply the same rule themselves, and
// return every structure from a virtual function in memory.
void Compiler::MangleDescriptorReturnType( TypeDescriptor& retType, const TextRange& range )
{
	if( retType.parm ) {
		if( retType.type == ArgType::Struct ) {
			// We can save the interpreter work by compiling down this info now, thereby allowing
			// for improved run-time performance
			size_t byteSize = ( (StBehavior*) GetObj( FromOop<ObjectPtr>( retType.parm ) ) )->instSpec.extraSpec;

			if( byteSize != 0 ) {
				if( byteSize == 1 || byteSize == 2 || byteSize == 4 )
					retType.type = ArgType::Struct32;
				else if( byteSize == 8 )
					retType.type = ArgType::Struct64;
			}
		}
	}

	if( m_ok && retType.parm ) {
		retType.parm = static_cast<Oop>( AddToFrame( retType.parm, range, LiteralType::Normal ) );
		_ASSERTE( retType.parm == 1 );
	}
}

ExternalMethodDescriptor& Compiler::BuildDescriptorLiteral( TypeDescriptor types[], argcount_t argcount, DeclSpec decl, LPUTF8 szProcName )
{
	_ASSERTE( szProcName );
	argcount_t argsLen = argcount;
	{
		for( size_t i = 1; i <= argcount; i++ )
			if( types[ i ].parm )
				argsLen++;
	}

	size_t procNameSize = strlen( (LPCSTR) szProcName ) + 1;
	size_t size = sizeof( ExternalMethodDescriptor ) + argsLen + procNameSize;
	size_t index = AddToFrame( ToOop( VmApi::NewByteArray( size ) ), LastTokenRange(), LiteralType::Normal );

	// This must be the first literal in the frame!
	_ASSERTE( index == 0 );

	ObjectPtr argArray = FromOop<ObjectPtr>( m_literalFrame[ index ] );
	auto pb = FetchBytesOf( argArray );
	ExternalMethodDescriptor& argsEtc = *(ExternalMethodDescriptor*) pb;

	argsEtc.descriptor.callConv = static_cast<uint8_t>( decl );
	MangleDescriptorReturnType( types[ 0 ], types[ 0 ].range );
	argsEtc.descriptor.returnType = static_cast<uint8_t>( types[ 0 ].type );
	argsEtc.descriptor.returnParm = static_cast<uint8_t>( types[ 0 ].parm );

	// At the moment we build the descriptor in argument order, but the literal
	// indices preceed the types because the call primitive reads the literal
	// in reverse order (because the arguments must be pushed onto the stack in
	// the reverse order that they are on the Smalltalk stack - i.e. pop from
	// Smalltalk, push onto machine stack)
	argsLen = 0;
	for( size_t i = 1; m_ok && i <= argcount; i++ ) {
		// Any types with a literal argument are added to frame (only ExtCallArgSTRUCT at present)
		if( types[ i ].parm ) {
			size_t frameIndex = AddToFrame( types[ i ].parm, types[ i ].range, LiteralType::Normal );
			_ASSERTE( frameIndex <= UINT8_MAX );
			argsEtc.descriptor.args[ argsLen++ ] = static_cast<uint8_t>( frameIndex );
		}
		argsEtc.descriptor.args[ argsLen++ ] = static_cast<uint8_t>( types[ i ].type );
	}
	_ASSERTE( argsLen < 256 && argsLen >= argcount );
	argsEtc.descriptor.argsLen = static_cast<uint8_t>( argsLen );

	// Shove the procName (store ordinal as string too) on the end
	strcpy_s( (char*) argsEtc.descriptor.args + argsLen, procNameSize, (LPCSTR) szProcName );
	return argsEtc;
}

void Compiler::ParseLibCall( DeclSpec decl, PrimitiveIndex callPrim )
{
	if( decl > DeclSpec::CDecl ) {
		CompileError( ParseError::UnsupportedCallConv );
		return;
	}

	_ASSERTE( decl == DeclSpec::StdCall || decl == DeclSpec::CDecl );

	// Parse an external library call
	_ASSERTE( LiteralCount() == 0 );
	NextToken();

	TypeDescriptor args[ ARG_LIMIT ];
	TextRange retTypeRange = ThisTokenRange();
	ParseExtCallArgument( args[ 0 ] );
	if( !m_ok )
		return;

	// Temporary bodge until VM call prim can handle variant return type correctly
	if( args[ 0 ].type == ArgType::Variant ) {
		args[ 0 ].type = ArgType::Struct;

		// Because VARIANT is not in the base image, cannot be used as a return type
		// until ActiveX Automation Package has been loaded
		ObjectPtr structClass = WellKnownObject( WellKnown::ClassVARIANT );
		if( structClass == Nil() ) {
			CompileError( retTypeRange, ParseError::UndefinedClass );
			return;
		}

		args[ 0 ].parm = ToOop( structClass );
	}

	// Function name or ordinal
	m_primitiveIndex = static_cast<uintptr_t>( callPrim );
	m_compiledMethodClass = WellKnownObject( WellKnown::ClassExternalMethod );

	argcount_t argcount;

	LexToken tok = ThisToken();
	// Function names must be ASCII, or an ordinal
	if( tok != LexToken::AnsiStringConst && tok != LexToken::NameConst && tok != LexToken::SmallIntegerConst )
		CompileError( ParseError::ExpectFnName );
	else {
		std::u8string procName = ThisTokenText();
		// Now create an array of argument types

		// Now create an array of argument types
		argcount = ParseExtCallArgs( args + 1 );

		if( m_ok ) {
			// We have to add the arg array whether we have args or
			// not in order to provide space for the proc address cache
			// and to store the procName (which it placed after the args
			// because it is of variable length). We also allow 1 extra
			// byte to Null terminate the proc address - since new byte
			// objects are automatically initialized to zeros, we do not
			// need to actually set this null termiator.
			//

			BuildDescriptorLiteral( args, argcount, decl, procName.c_str() );
		}
	}
}

ObjectPtr Compiler::FindExternalClass( const std::u8string& strClass, const TextRange& range )
{
	// Maybe it will be a class name
	ObjectPtr structClass = FindGlobal( strClass );
	if( structClass == Nil() ) {
		CompileError( range, ParseError::UndefinedClass );
		return nullptr;
	}

	if( !VmApi::IsAClass( structClass ) ) {
		CompileError( range, ParseError::InvalidStructArg );
		return nullptr;
	}

	StBehavior& behavior = *(StBehavior*) GetObj( structClass );
	if( behavior.instSpec.pointers && behavior.instSpec.fixedFields < 1 ) {
		CompileError( range, ParseError::InvalidStructArg );
		return nullptr;
	}

	return structClass;
}

void Compiler::ParseExternalClass( const std::u8string& strClass, TypeDescriptor& descriptor )
{
	ObjectPtr structClass = FindExternalClass( strClass, descriptor.range );
	if( m_ok ) {
		StBehavior& behavior = *(StBehavior*) GetObj( structClass );
		if( ThisTokenIsBinary( '*' ) ) {
			descriptor.range.m_stop = ThisTokenRange().m_stop;
			NextToken();
			if( ThisTokenIsBinary( '*' ) ) {
				descriptor.range.m_stop = ThisTokenRange().m_stop;
				NextToken();
				if( behavior.instSpec.indirect )
					// One level of indirection implied, cannot have 3
					CompileError( descriptor.range, ParseError::NotIndirectable, ToOop( NewUtf8String( strClass ) ) );
				else {
					// Double indirections always use LPPVOID type
					descriptor.type = ArgType::lppVoid;
					descriptor.parm = 0;
				}
			} else if( behavior.instSpec.indirect ) {
				// One level of indirection already implied, totalling two
				descriptor.type = ArgType::lppVoid;
				descriptor.parm = 0;
			} else {
				descriptor.type = TypeForStructPointer( structClass );
				descriptor.parm = ToOop( structClass );
			}
		} else {
			// For efficiency/space saving, convert special recognised structure types
			_ASSERTE( structClass != WellKnownObject( WellKnown::ClassExternalAddress ) );
			_ASSERTE( structClass != WellKnownObject( WellKnown::ClassExternalHandle ) );

			// No explicit indirection, but there may be implicit
			if( behavior.instSpec.indirect )
				descriptor.type = ArgType::lpStruct;
			else
				descriptor.type = ArgType::Struct;
			descriptor.parm = ToOop( structClass );
		}
	}
}

ArgType Compiler::TypeForStructPointer( ObjectPtr oteStructClass )
{
	ObjectPtr oteUnkClass = WellKnownObject( WellKnown::ClassIUnknown );
	return ( oteUnkClass != Nil() && VmApi::InheritsFrom( oteStructClass, oteUnkClass ) )
			   ? ArgType::ComPtr
			   : ArgType::lpStruct;
}

// Answers true if an argument type was parsed, else false. Advances over argument if parsed.
void Compiler::ParseExtCallArgument( TypeDescriptor& answer )
{
	switch( ThisToken() ) {
	case LexToken::NameConst: {
		// Table of arg types
		// N.B. THIS SHOULD MATCH THE ExtCall::ArgType ENUM...
		struct ArgTypeDefn {
			LPUTF8 name;
			ArgType type;
			LPUTF8 indirectClass;
		};

		static ArgTypeDefn argTypes[] = {
			{ u8"sdword", ArgType::Int32, (LPUTF8) ArgType::lpVoid },
			{ u8"dword", ArgType::UInt32, (LPUTF8) ArgType::lpVoid },
			{ u8"intptr", ArgType::IntPtr, (LPUTF8) ArgType::lpVoid },
			{ u8"uintptr", ArgType::UIntPtr, (LPUTF8) ArgType::lpVoid },
			{ u8"lpvoid", ArgType::lpVoid, (LPUTF8) ArgType::lppVoid },
			{ u8"handle", ArgType::Handle, (LPUTF8) ArgType::lpVoid },
			{ u8"lppvoid", ArgType::lppVoid, nullptr },
			{ u8"lpstr", ArgType::lpStr, (LPUTF8) ArgType::lppVoid },
			{ u8"bool", ArgType::Bool, (LPUTF8) ArgType::lpVoid },
			{ u8"void", ArgType::Void, (LPUTF8) ArgType::lpVoid },
			{ u8"double", ArgType::Double, (LPUTF8) ArgType::lpVoid },
			{ u8"float", ArgType::Float, (LPUTF8) ArgType::lpVoid },
			{ u8"hresult", ArgType::HResult, (LPUTF8) ArgType::lpVoid },
			{ u8"ntstatus", ArgType::NTStatus, (LPUTF8) ArgType::lpVoid },
			{ u8"errno", ArgType::Errno, (LPUTF8) ArgType::lpVoid },
			{ u8"char", ArgType::Char, (LPUTF8) ArgType::lpStr },
			{ u8"byte", ArgType::UInt8, (LPUTF8) ArgType::lpVoid },
			{ u8"sbyte", ArgType::Int8, (LPUTF8) ArgType::lpVoid },
			{ u8"word", ArgType::UInt16, (LPUTF8) ArgType::lpVoid },
			{ u8"sword", ArgType::Int16, (LPUTF8) ArgType::lpVoid },
			{ u8"oop", ArgType::Oop, (LPUTF8) ArgType::lppVoid },
			{ u8"lpwstr", ArgType::lpwStr, (LPUTF8) ArgType::lppVoid },
			{ u8"bstr", ArgType::Bstr, (LPUTF8) ArgType::lppVoid },
			{ u8"qword", ArgType::UInt64, (LPUTF8) ArgType::lpVoid },
			{ u8"sqword", ArgType::Int64, (LPUTF8) ArgType::lpVoid },
			{ u8"ote", ArgType::Ote, (LPUTF8) ArgType::lppVoid },
			{ u8"variant", ArgType::Variant, ( LPUTF8 ) "VARIANT" },
			{ u8"varbool", ArgType::VarBool, (LPUTF8) ArgType::lpVoid },
			{ u8"guid", ArgType::Guid, ( LPUTF8 ) "REFGUID" },
			{ u8"date", ArgType::Date, ( LPUTF8 ) "DATE" },
			{ u8"bool8", ArgType::Bool8, (LPUTF8) ArgType::lpVoid },
			{ u8"char32", ArgType::Char32, (LPUTF8) ArgType::lpVoid },
			{ u8"char16", ArgType::Char16, (LPUTF8) ArgType::lpwStr },
			// Convert a few class types to the special types to save space and time
			{ u8"ExternalAddress", ArgType::lpVoid, (LPUTF8) ArgType::lppVoid },
			{ u8"ExternalHandle", ArgType::Handle, (LPUTF8) ArgType::lpVoid },
			{ u8"BSTR", ArgType::Bstr, (LPUTF8) ArgType::lppVoid },
			{ u8"VARIANT", ArgType::Variant, ( LPUTF8 ) "VARIANT" },
			{ u8"SDWORD", ArgType::Int32, (LPUTF8) ArgType::lpVoid },
			{ u8"DWORD", ArgType::UInt32, (LPUTF8) ArgType::lpVoid },
			{ u8"LPVOID", ArgType::lpVoid, (LPUTF8) ArgType::lppVoid },
			{ u8"DOUBLE", ArgType::Double, (LPUTF8) ArgType::lpVoid },
			{ u8"FLOAT", ArgType::Float, (LPUTF8) ArgType::lpVoid },
			{ u8"HRESULT", ArgType::HResult, (LPUTF8) ArgType::lpVoid },
			{ u8"NTSTATUS", ArgType::NTStatus, (LPUTF8) ArgType::lpVoid },
			{ u8"BYTE", ArgType::UInt8, (LPUTF8) ArgType::lpVoid },
			{ u8"SBYTE", ArgType::Int8, (LPUTF8) ArgType::lpVoid },
			{ u8"WORD", ArgType::UInt16, (LPUTF8) ArgType::lpVoid },
			{ u8"SWORD", ArgType::Int16, (LPUTF8) ArgType::lpVoid },
			{ u8"LPWSTR", ArgType::lpwStr, (LPUTF8) ArgType::lppVoid },
			{ u8"QWORD", ArgType::UInt64, (LPUTF8) ArgType::lpVoid },
			{ u8"ULARGE_INTEGER", ArgType::UInt64, (LPUTF8) ArgType::lpVoid },
			{ u8"SQWORD", ArgType::Int64, (LPUTF8) ArgType::lpVoid },
			{ u8"LARGE_INTEGER", ArgType::Int64, (LPUTF8) ArgType::lpVoid },
			{ u8"GUID", ArgType::Guid, ( LPUTF8 ) "REFGUID" },
			{ u8"IID", ArgType::Guid, ( LPUTF8 ) "REFGUID" },
			{ u8"CLSID", ArgType::Guid, ( LPUTF8 ) "REFGUID" },
			{ u8"VARIANT_BOOL", ArgType::VarBool, (LPUTF8) ArgType::lpVoid },
		};

		answer.range = ThisTokenRange();
		std::u8string strToken = ThisTokenText();
		NextToken();

		// Scan the table
		for( size_t i = 0; i < sizeof( argTypes ) / sizeof( ArgTypeDefn ); i++ ) {
			if( strToken == argTypes[ i ].name ) {
				answer.type = argTypes[ i ].type;
				answer.parm = 0;

				if( ThisToken() == LexToken::Binary && !ThisTokenIsBinary( '>' ) ) {
					// At least a single indirection to a standard type
					uint8_t ch;
					while( ( ch = PeekAtChar() ) != '>' && IsAnsiBinaryChar( ch ) )
						Step();

					std::u8string strModifier = ThisTokenText();
					unsigned indirections = strModifier == ( LPUTF8 ) "**" ? 2 : strModifier == ( LPUTF8 ) "*" ? 1
																											   : 0;
					if( indirections == 0 )
						CompileError( TextRange( ThisTokenRange().m_start, CharPosition() ), ParseError::BadExtTypeQualifier );
					answer.range.m_stop = ThisTokenRange().m_stop;
					NextToken();
					LPUTF8 szClass = argTypes[ i ].indirectClass;
					// Indirection to a built-in type?
					if( szClass <= LPUTF8( ArgType::Struct ) ) {
						if( !szClass || ( indirections > 1 && szClass == LPUTF8( ArgType::lppVoid ) ) )
							// Cannot indirect this type
							CompileError( TextRange( answer.range.m_start, LastTokenRange().m_stop ), ParseError::NotIndirectable, ToOop( NewUtf8String( strToken ) ) );

						if( indirections > 1 )
							answer.type = ArgType::lppVoid;
						else
							answer.type = ArgType( reinterpret_cast<uintptr_t>( szClass ) & UINT8_MAX );
						answer.parm = 0;
					} else {
						// Try looking up the specified (special) class
						ObjectPtr structClass = FindExternalClass( szClass, answer.range );
						if( m_ok ) {
							// Indirection to a recognised struct class
							if( indirections > 1 ) {
								answer.type = ArgType::lppVoid;
								answer.parm = 0;
							} else {
								// Single indirection, perhaps already accounted for
								// through use of indirection class in table.
								answer.type = TypeForStructPointer( structClass );
								answer.parm = ToOop( structClass );
							}
						}
					}
				}

				// Located one of the special types in the table, return it
				return;
			}
		}

		// Couldn't find the name in the table, so try looking it up as an external struct
		ParseExternalClass( strToken, answer );
	}
		return;

	default:
		CompileError( ParseError::ExpectExtType );
		break;
	}

	if( m_ok )
		NextToken();
}

void Compiler::ParseBlock( textpos_t textPosition )
{
	PushNewScope( textPosition );

	NextToken();

	// This Nop is needed in case the block is a jump target, as this then
	// allows us to insert the push instructions for any copied values
	GenNop();

	// Parse the block arguments
	argcount_t nArgs = ParseBlockArguments( textPosition );

	textpos_t stop = textpos_t::npos;
	if( m_ok ) {
		// Block copy instruction has an implicit jump
		ip_t blockCopyMark = GenInstruction( OpCode::BlockCopy );
		m_bytecodes[ blockCopyMark ].m_pScope = m_pCurrentScope;
		// Block copy has 6 extension bytes, most filled in later
		GenData( static_cast<uint8_t>( nArgs ) );
		GenData( 0 );
		GenData( 0 );
		GenData( 0 );
		GenData( 0 );
		GenData( 0 );

		ParseTemporaries();

		// Generate the block's body
		ParseBlockStatements();
		ip_t endOfBlockPos = GenReturn( OpCode::ReturnBlockStackTop );
		m_bytecodes[ endOfBlockPos ].m_pScope = m_pCurrentScope;
		// Generate text map entry for the Return
		AddTextMap( endOfBlockPos, textPosition, ThisTokenRange().m_stop );

		// Fill in the target of the block copy's implicit jump (which will be the following Nop)
		const ip_t endOfBlockNopPos = GenNop();
		m_bytecodes[ endOfBlockNopPos ].AddJumpTo();
		m_bytecodes[ blockCopyMark ].MakeJumpTo( endOfBlockNopPos );

		if( ThisToken() == LexToken::CloseSquare ) {
			stop = ThisTokenRange().m_stop;
			NextToken();
		} else {
			stop = LastTokenRange().m_stop;
			if( m_ok )
				CompileError( TextRange( textPosition, stop ), ParseError::BlockNotClosed );
		}
	}

	PopScope( stop != textpos_t::npos ? LastTokenRange().m_stop : stop );
}

argcount_t Compiler::ParseBlockArguments( const textpos_t blockStart )
{
	argcount_t argcount = 0;
	while( m_ok && ThisTokenIsSpecial( ':' ) ) {
		if( NextToken() == LexToken::NameConst ) {
			// Get temporary name
			AddArgument( ThisTokenText(), ThisTokenRange() );
			argcount++;
		} else
			CompileError( ParseError::ExpectVariable );
		NextToken();
	}
	if( argcount ) {
		if( ThisTokenIsBinary( TEMPS_DELIMITER ) )
			NextToken();
		else
			CompileError( TextRange( blockStart, LastTokenRange().m_stop ), ParseError::BlockArgListNotClosed );
	}
	return argcount;
}

ObjectPtr Compiler::ParseArray()
{
	// Temporarily add the literal elements of this array to a local buffer.
	// When done we'll gather them all into a new array and just add this
	// to the frame itself.
	//
	OopVector elems;
	elems.reserve( 16 );

	textpos_t arrayStart = ThisTokenRange().m_start;

	NextToken();
	while( m_ok && !ThisTokenIsClosing() ) {
		switch( ThisToken() ) {
		case LexToken::SmallIntegerConst: {
			Oop oopElement = VmApi::NewSignedInteger( ThisTokenInteger() );
			elems.push_back( oopElement );
			VmApi::AddReference( oopElement );
			VmApi::MakeImmutable( oopElement, true );
			NextToken();
		} break;

		case LexToken::LargeIntegerConst:
		case LexToken::ScaledDecimalConst: {
			// Result of NewNumber already has ref. count
			Oop oopElem = NewNumber( ThisTokenText() );
			VmApi::MakeImmutable( oopElem, true );
			elems.push_back( oopElem );
			NextToken();
		} break;

		case LexToken::FloatingConst: {
			Oop oopFloat = ToOop( VmApi::NewFloat( ThisTokenFloat() ) );
			elems.push_back( oopFloat );
			VmApi::AddReference( oopFloat );
			VmApi::MakeImmutable( oopFloat, true );
			NextToken();
		} break;

		case LexToken::NilConst:
			elems.push_back( ToOop( Nil() ) );
			NextToken();
			break;

		case LexToken::TrueConst:
			elems.push_back( ToOop( WellKnownObject( WellKnown::True ) ) );
			NextToken();
			break;

		case LexToken::FalseConst:
			elems.push_back( ToOop( WellKnownObject( WellKnown::False ) ) );
			NextToken();
			break;

		case LexToken::NameConst: {
			ObjectPtr oteElement = InternSymbol( ThisTokenText() );
			Oop oopElement = ToOop( oteElement );
			elems.push_back( oopElement );
			VmApi::AddReference( oopElement );
			NextToken();
		} break;

		case LexToken::SymbolConst:
		case LexToken::NameColon: {
			std::u8string name = ThisTokenText();
			while( IsIdentifierFirst( PeekAtChar() ) ) {
				NextToken();
				name += ThisTokenText();
			}
			Oop oopSymbol = ToOop( InternSymbol( name ) );
			elems.push_back( oopSymbol );
			VmApi::AddReference( oopSymbol );
			NextToken();
		} break;

		case LexToken::ArrayBegin:
		case LexToken::Binary: {
			if( ThisToken() == LexToken::ArrayBegin || ThisTokenIsBinary( '(' ) ) {
				ObjectPtr array = ParseArray();
				if( m_ok ) {
					_ASSERTE( array );
					Oop oopArray = ToOop( array );
					elems.push_back( oopArray );
					VmApi::AddReference( oopArray );
					VmApi::MakeImmutable( oopArray, true );
				}
				break;
			}

			if( ThisTokenIsBinary( '-' ) ) {
				Oop oopElement;
				uint8_t ch = PeekAtChar();
				// Look for negation, but first see if in fact
				// we have a binary selector
				if( IsAnsiBinaryChar( ch ) ) {
					do {
						Step();
					} while( IsAnsiBinaryChar( PeekAtChar() ) );
					oopElement = ToOop( InternSymbol( ThisTokenText() ) );
					NextToken();
				} else if( IsDigit( ch ) ) {
					NextToken();
					LexToken tokenType = ThisToken();
					if( tokenType == LexToken::SmallIntegerConst ) {
						oopElement = VmApi::NewSignedInteger( -ThisTokenInteger() );
						NextToken();
					} else if( tokenType == LexToken::LargeIntegerConst || tokenType == LexToken::ScaledDecimalConst ) {
						std::u8string valuetext = ( LPUTF8 ) "-";
						valuetext += ThisTokenText();
						oopElement = NewNumber( valuetext.c_str() );
						// Return value has an elevated ref. count which we assume here
						elems.push_back( oopElement );
						NextToken();
						break;
					} else if( tokenType == LexToken::FloatingConst ) {
						oopElement = ToOop( VmApi::NewFloat( -ThisTokenFloat() ) );
						NextToken();
					}
				} else {
					oopElement = ToOop( InternSymbol( ThisTokenText() ) );
					NextToken();
				}

				elems.push_back( oopElement );
				VmApi::AddReference( oopElement );
				break;
			}

			while( IsAnsiBinaryChar( PeekAtChar() ) )
				Step();
			Oop oopSymbol = ToOop( InternSymbol( ThisTokenText() ) );
			elems.push_back( oopSymbol );
			VmApi::AddReference( oopSymbol );
			NextToken();
			break;
		}

		case LexToken::CharConst: {
			Oop oopChar = ToOop( VmApi::NewCharacter( static_cast<char32_t>( ThisTokenInteger() ) ) );
			VmApi::AddReference( oopChar );
			elems.push_back( oopChar );
			NextToken();
		} break;

		case LexToken::AnsiStringConst: {
			LPUTF8 szLiteral = ThisTokenText();
			ObjectPtr oteString = *szLiteral
								 ? NewAnsiString( szLiteral )
								 : WellKnownObject( WellKnown::EmptyString );
			Oop oopString = ToOop( oteString );
			elems.push_back( oopString );
			VmApi::AddReference( oopString );
			VmApi::MakeImmutable( oopString, true );
			NextToken();
		} break;

		case LexToken::Utf8StringConst: {
			LPUTF8 szLiteral = ThisTokenText();
			ObjectPtr oteString = *szLiteral
								 ? NewUtf8String( szLiteral )
								 : WellKnownObject( WellKnown::EmptyString );
			Oop oopString = ToOop( oteString );
			elems.push_back( oopString );
			VmApi::AddReference( oopString );
			VmApi::MakeImmutable( oopString, true );
			NextToken();
		} break;

		case LexToken::ExprConstBegin: {
			Oop oopConst = ParseConstExpression();
			elems.push_back( oopConst );
			// Return from ParseConstExpression() already has elevated ref. count
			// Don't think its right to make an arbitrary object immutable here - only literals should be immutable
			// VmApi::MakeImmutable(oopConst, TRUE);
			NextToken();
		} break;

		case LexToken::ByteArrayBegin: {
			Oop oopBytes = ToOop( ParseByteArray() );
			if( m_ok ) {
				elems.push_back( oopBytes );
				VmApi::AddReference( oopBytes );
				VmApi::MakeImmutable( oopBytes, true );
			}
		} break;

		default:
			CompileError( ParseError::BadTokenInArray );
			NextToken();
			break;
		}
	}

	if( m_ok ) {
		if( ThisToken() == LexToken::CloseParen ) {
			ObjectPtr arrayPointer;

			if( elems.empty() ) {
				arrayPointer = WellKnownObject( WellKnown::EmptyArray );
			} else {
				// Gather new literals into a new array
				const size_t elemcount = elems.size();
				arrayPointer = VmApi::NewArray( elemcount );
				StVarObject& array = *(StVarObject*) GetObj( arrayPointer );
				for( size_t i = 0; i < elemcount; i++ ) {
					Oop object = elems[ i ];
// We've already inc'd ref count of the elements
#ifdef _DEBUG
					VmApi::StorePointerWithValue( &array.fields[ i ], object );
					VmApi::RemoveReference( object );
#else
					array.fields[ i ] = object;
#endif
				}
			}
			NextToken();
			return arrayPointer;
		} else
			CompileError( TextRange( arrayStart, LastTokenRange().m_stop ), ParseError::ArrayNotClosed );
	}

	// It failed, so destroy all the new bits and pieces
	for( OopVector::iterator it = elems.begin(); it != elems.end(); it++ )
		VmApi::RemoveReference( *it );

	return 0;
}

ObjectPtr Compiler::ParseByteArray()
{
	// Temporarily add the literal elements of this array to a local buffer.
	// When done we'll gather them all into a new array and just add this
	// to the frame itself.
	// A byte array may be any length.
	//
	std::vector<uint8_t> elems;
	textpos_t start = ThisTokenRange().m_start;

	NextToken();
	while( m_ok && !ThisTokenIsClosing() ) {
		switch( ThisToken() ) {
		case LexToken::SmallIntegerConst: {
			int32_t intVal = ThisTokenInteger();
			if( intVal < 0 || intVal > UINT8_MAX ) {
				CompileError( ParseError::BadValueInByteArray );
				NextToken();
				break;
			}
			elems.push_back( static_cast<uint8_t>( intVal ) );
			NextToken();
		} break;

		case LexToken::LargeIntegerConst: {
			Oop li = NewNumber( ThisTokenText() );
			if( IsIntegerObject( li ) ) {
				intptr_t nVal = IntegerValueOf( li );
				if( nVal < 0 || nVal > UINT8_MAX )
					CompileError( ParseError::BadValueInByteArray );
				else
					elems.push_back( static_cast<uint8_t>( ThisTokenInteger() ) );
				NextToken();
				break;
			} else
				VmApi::RemoveReference( li );

			CompileError( ParseError::BadValueInByteArray );
			NextToken();
		} break;

		default:
			CompileError( ParseError::BadValueInByteArray );
			NextToken();
			break;
		}
	}

	ObjectPtr arrayPointer = 0;
	if( m_ok ) {
		if( ThisToken() == LexToken::CloseSquare ) {
			arrayPointer = VmApi::NewByteArray( elems.size() );
			uint8_t* pb = FetchBytesOf( arrayPointer );
			memcpy( pb, elems.data(), elems.size() );
			NextToken();
		} else
			CompileError( TextRange( start, LastTokenRange().m_stop ), ParseError::ByteArrayNotClosed );
	}
	return arrayPointer;
}

// N.B. Return value has artificially inc'd ref. count
Oop Compiler::ParseConstExpression()
{
	// We have to create a new compiler to compile and evaluate the
	// subsequent expression in the context of the current class's class.
	Compiler* pCompiler = new Compiler;

	Oop result;
	size_t len;
	__try {
		_ASSERTE( m_compilerObject && m_notifier );
		CompilerFlags flags = m_flags & ~CompilerFlags::DebugMethod;

		ObjectPtr oteSelf = VmApi::IsAMetaclass( m_class ) ? reinterpret_cast<StMetaclass*>( GetObj( m_class ) )->instanceClass.get() : m_class;
		Oop contextOop = ToOop( oteSelf );
		TextRange tokRange = ThisTokenRange();
		ObjectPtr oteMethod = pCompiler->CompileExpression( Text(), m_compilerObject, m_notifier, contextOop, flags, len, tokRange.m_stop + 1 );
		if( pCompiler->m_ok && pCompiler->ThisToken() != LexToken::CloseParen )
			CompileError( TextRange( tokRange.m_start, tokRange.m_stop + len ), ParseError::StaticExprNotClosed );

		if( pCompiler->m_ok && oteMethod != Nil() ) {
			StCompiledMethod& exprMethod = *(StCompiledMethod*) GetObj( oteMethod );

			// Add all the literals in the expression to the end of the literal frame of this method as this
			// allows normal references search to work in IDE
			const size_t loopEnd = pCompiler->LiteralCount();
			for( size_t i = 0; i < loopEnd; i++ ) {
				Oop oopLiteral = exprMethod.aLiterals[ i ];
				_ASSERTE( oopLiteral );
				if( !IsIntegerObject( oopLiteral ) &&
					( VmApi::IsKindOf( oopLiteral, WellKnownObject( WellKnown::ClassSymbol ) ) ||
					  VmApi::IsAClass( FromOop<ObjectPtr>( oopLiteral ) ) ||
					  VmApi::IsKindOf( oopLiteral, WellKnownObject( WellKnown::ClassVariableBinding ) ) ||
					  VmApi::IsKindOf( oopLiteral, WellKnownObject( WellKnown::ClassArray ) ) ) )
					AddToFrame( oopLiteral, LastTokenRange(), LiteralType::ReferenceOnly );
			}

			VmApi::AddReference( ToOop( oteMethod ) );
			result = this->EvaluateExpression( Text(), tokRange.m_stop + 1, tokRange.m_stop + len - 1, oteMethod, contextOop, Nil() );
			VmApi::RemoveReference( ToOop( oteMethod ) );
		} else
			result = ToOop( Nil() );
	} __finally {
		m_ok = pCompiler->Ok();
		delete pCompiler;
	}

	// Update source pointer
	AdvanceCharPtr( len );
	return result;
}

Oop Compiler::EvaluateExpression( LPUTF8 source, textpos_t start, textpos_t end, ObjectPtr oteMethod, Oop contextOop, ObjectPtr pools )
{
	std::u8string exprSource( source, static_cast<size_t>( start ), static_cast<size_t>( end - start + 1 ) );
	return EvaluateExpression( exprSource.c_str(), oteMethod, contextOop, pools );
}

void Compiler::GetInstVars()
{
	_ASSERTE( !m_instVarsInitialized );

	if( m_class != WellKnownObject( WellKnown::ClassUndefinedObject ) ) {
		ObjectPtr arrayPointer = InstVarNamesOf( m_class ); // May throw SE_VMCALLBACKUNWIND
		if( VmApi::FetchClassOf( ToOop( arrayPointer ) ) != WellKnownObject( WellKnown::ClassArray ) ) {
			// #allInstVarNames incorrect result
			CompileError( CompileTextRange(), ParseError::BadContext );
			VmApi::RemoveReference( ToOop( arrayPointer ) );
			return;
		}

		// We now have an arrayPointer with a list of Strings (or Symbols) that are the
		// instance variable names.
		//
		StVarObject& array = *(StVarObject*) GetObj( arrayPointer );
		const size_t len = FetchWordLengthOf( arrayPointer );
		// Too many inst vars?
		if( len > UINT8_MAX )
			CompileError( CompileTextRange(), ParseError::BadContext );
		// We know how many inst vars there are in advance of compilation, and this
		// array does not, therefore, need to be dynamic
		m_instVars.resize( len );
		for( size_t i = 0; i < len; i++ ) {
			// Copy the names from the Array into our m_instVars array.
			ObjectPtr ote = FromOop<ObjectPtr>( array.fields[ i ] );
			auto pb = FetchBytesOf( ote );
			m_instVars[ i ] = reinterpret_cast<LPUTF8>( pb );
		}

		// We don't need the array of inst var names any more
		VmApi::RemoveReference( ToOop( arrayPointer ) );
	}
	m_instVarsInitialized = true;
}

///////////////////////////////////

void Compiler::GetContext( ObjectPtr workspacePools )
{
	// Instance variables are now acquired lazily to avoid cost when compiling simple methods

	// Validate the workspace pools
	bool poolsOk = true;
	if( IsIntegerObject( ToOop( workspacePools ) ) )
		poolsOk = false;
	else {
		m_oopWorkspacePools = workspacePools;
		if( workspacePools != Nil() ) {
			if( VmApi::FetchClassOf( ToOop( m_oopWorkspacePools ) ) != WellKnownObject( WellKnown::ClassArray ) )
				poolsOk = false;
			else {
				StVarObject& pools = *(StVarObject*) GetObj( m_oopWorkspacePools );
				const size_t len = FetchWordLengthOf( m_oopWorkspacePools );
				if( len == 0 )
					m_oopWorkspacePools = Nil();
				else
					for( size_t i = 0; i < len; i++ ) {
						Oop oopPool = pools.fields[ i ];
						if( IsIntegerObject( oopPool ) ) {
							poolsOk = false;
							break;
						} else {
							// At the moment there is no further verification we can do here
						}
					}
			}
		}
	}

	if( !poolsOk )
		CompileError( ParseError::BadPools ); // The workspace pools were invalid in some way
}
///////////////////////////////////
#ifdef _DEBUG

bool Compiler::IsBlock( Oop oop )
{
	return VmApi::IsKindOf( Oop( oop ), WellKnownObject( WellKnown::ClassBlockClosure ) ) != 0;
}

void Compiler::AssertValidIpForTextMapEntry( ip_t ip, bool bFinal )
{
	if( ip == ip_t::npos )
		return;
	_ASSERTE( ip <= LastIp() );
	const Bytecode& bc = m_bytecodes[ ip ];
	if( bc.IsData() ) {
		_ASSERTE( ip > ip_t::zero );
		const Bytecode& prev = m_bytecodes[ ip - 1 ];
		_ASSERTE( prev.IsOpCode() );
		_ASSERTE( ( static_cast<OpCode>( bc.m_byte ) == OpCode::PopStoreTemp && ( prev.Opcode() == OpCode::IncrementTemp || prev.Opcode() == OpCode::DecrementTemp ) ) || ( static_cast<OpCode>( bc.m_byte ) == OpCode::StoreTemp && ( prev.Opcode() == OpCode::IncrementPushTemp || prev.Opcode() == OpCode::DecrementPushTemp ) ) );
	} else {
		_ASSERTE( bc.Opcode() == OpCode::Nop || bc.m_pScope != nullptr );

		// Must be a message send, store (assignment), return, push of the empty block,
		// or the first instruction in a block
		ip_t prevIp = ip - 1;
		while( prevIp >= ip_t::zero && ( m_bytecodes[ prevIp ].IsData() || m_bytecodes[ prevIp ].Opcode() == OpCode::Nop ) )
			--prevIp;
		const Bytecode* prev = prevIp < ip_t::zero ? nullptr : &m_bytecodes[ prevIp ];
		bool isFirstInBlock = prev != nullptr && ( prev->Opcode() == OpCode::BlockCopy || ( bc.m_pScope == nullptr
																							  ? bc.Opcode() == OpCode::Nop && prev != nullptr && prev->IsUnconditionalJump()
																							  : bc.m_pScope->RealScope()->IsBlock() && ( bc.m_pScope->RealScope()->InitialIp() == ip || bc.m_pScope != prev->m_pScope || bc.m_pScope->RealScope() != prev->m_pScope->RealScope() ) ) );
		if( bFinal && WantDebugMethod() ) {
			// If not at the start of a method or block, then a text map entry should only occur after a Break
			// or (when stripping unreachable code) if the byte immediately follows an unconditional return/jump
			_ASSERTE( ip == ip_t::zero || isFirstInBlock || bc.IsConditionalJump() || ( bc.IsShortPushConst() && IsBlock( m_literalFrame[ bc.IndexOfShortPushConst() ] ) ) || ( bc.Opcode() == OpCode::PushConst && IsBlock( m_literalFrame[ m_bytecodes[ ip + 1 ].m_byte ] ) ) || ( prev->IsBreak() || ( !bc.IsJumpTarget() && ( prev->IsReturn() || prev->IsLongJump() ) ) ) );
		}

		_ASSERTE( bc.IsSend() || bc.IsConditionalJump() || bc.IsStore() || bc.IsReturn() || ( bc.IsShortPushConst() && IsBlock( m_literalFrame[ bc.IndexOfShortPushConst() ] ) ) || ( bc.Opcode() == OpCode::PushConst && IsBlock( m_literalFrame[ m_bytecodes[ ip + 1 ].m_byte ] ) ) || ( isFirstInBlock ) || ( bc.IsConditionalJump() ) || ( bc.Opcode() == OpCode::IncrementTemp || bc.Opcode() == OpCode::DecrementTemp ) || ( bc.Opcode() == OpCode::IncrementStackTop || bc.Opcode() == OpCode::DecrementStackTop ) || ( bc.Opcode() == OpCode::IncrementPushTemp || bc.Opcode() == OpCode::DecrementPushTemp ) || ( bc.Opcode() == OpCode::IsZero ) );
	}
}

void Compiler::VerifyTextMap( bool bFinal )
{
	//_CrtCheckMemory();
	const size_t size = m_textMaps.size();
	for( size_t i = 0; i < size; i++ ) {
		const TextMap& textMap = m_textMaps[ i ];
		ip_t ip = textMap.m_ip;
		AssertValidIpForTextMapEntry( ip, bFinal );
	}
}

void Compiler::VerifyJumps()
{
	const ip_t end = LastIp();
	for( ip_t i = ip_t::zero; i <= end; i++ ) {
		const Bytecode& bc = m_bytecodes[ i ];
		if( bc.IsJumpSource() ) {
			_ASSERTE( bc.IsJumpInstruction() );
			_ASSERTE( bc.m_target <= end );
			const Bytecode& target = m_bytecodes[ bc.m_target ];
			_ASSERTE( !target.IsData() );
			_ASSERTE( target.m_jumpsTo > 0 );
		}
	}
}
#endif

ObjectPtr Compiler::GetTextMapObject()
{
	const size_t size = m_textMaps.size();
	ObjectPtr arrayPointer = VmApi::NewArray( size * 3 );
	StVarObject& array = *(StVarObject*) GetObj( arrayPointer );
	size_t arrayIndex = 0;
	for( size_t i = 0; i < size; i++ ) {
		const TextMap& textMap = m_textMaps[ i ];
		ip_t ip = textMap.m_ip;
		array.fields[ arrayIndex++ ] = IntegerObjectOf( static_cast<intptr_t>( ip ) + 1 );
		array.fields[ arrayIndex++ ] = IntegerObjectOf( static_cast<intptr_t>( textMap.m_start ) + 1 );
		array.fields[ arrayIndex++ ] = IntegerObjectOf( static_cast<intptr_t>( textMap.m_stop ) + 1 );
	}
	return arrayPointer;
}

inline void Compiler::BreakPoint()
{
	if( WantDebugMethod() )
		GenInstruction( OpCode::Break );
}

size_t Compiler::AddTextMap( ip_t ip, const TextRange& range )
{
	return AddTextMap( ip, range.m_start, range.m_stop );
}

// Add a new TextMap encoding the current char position and code position
// These need to be added in IP order.
size_t Compiler::AddTextMap( ip_t ip, const textpos_t textStart, const textpos_t textStop )
{
	if( !m_ok )
		return -1;
	_ASSERTE( ip <= LastIp() );
	// textStart can be equal to text length in order to specify an empty interval at the end of the method
	_ASSERTE( (intptr_t) textStart >= 0 && static_cast<size_t>( textStart ) <= TextLength() );
	_ASSERTE( static_cast<size_t>( textStop ) < TextLength() || textStop == textpos_t::npos );
	if( !WantTextMap() )
		return -1;
	_ASSERTE( m_bytecodes[ ip ].Opcode() != OpCode::Nop );
	m_textMaps.push_back( TextMap( ip, textStart, textStop ) );
	VerifyTextMap();
	return m_textMaps.size() - 1;
}

void Compiler::InsertTextMapEntry( ip_t ip, textpos_t textStart, textpos_t textStop )
{
	if( !WantTextMap() )
		return;

	const TextMapList::const_iterator end = m_textMaps.end();
	TextMapList::iterator it = m_textMaps.begin();
	for( ; it != end; it++ ) {
		const TextMap& tm = *it;
		if( tm.m_ip > ip )
			break;
	}
	m_textMaps.insert( it, TextMap( ip, textStart, textStop ) );
}

Compiler::TextMapList::iterator Compiler::FindTextMapEntry( ip_t ip )
{
	const TextMapList::const_iterator end = m_textMaps.end();
	for( TextMapList::iterator it = m_textMaps.begin(); it != end; it++ ) {
		const TextMap& tm = *it;
		if( tm.m_ip == ip )
			return it;
	}

	return m_textMaps.end();
}

bool Compiler::RemoveTextMapEntry( ip_t ip )
{
	if( !WantTextMap() )
		return true;

	TextMapList::iterator it = FindTextMapEntry( ip );
	if( it != m_textMaps.end() ) {
		const TextMap& tm = ( *it );
		const Bytecode& bc = m_bytecodes[ ip ];
		ptrdiff_t i = it - m_textMaps.begin();

		m_textMaps.erase( it );
		return true;
	} else
		return false;
}

bool Compiler::VoidTextMapEntry( ip_t ip )
{
	if( !WantTextMap() )
		return true;

	TextMapList::iterator it = FindTextMapEntry( ip );
	if( it != m_textMaps.end() ) {
		TextMap& tm = ( *it );
		tm.m_ip = ip_t::npos;
		return true;
	} else
		return false;
}
///////////////////////////////////

ObjectPtr Compiler::GetTempsMapObject()
{
	const size_t nScopes = m_allScopes.size();
	ObjectPtr arrayPointer = VmApi::NewArray( nScopes );
	StVarObject& array = *(StVarObject*) GetObj( arrayPointer );
	size_t arrayIndex = 0;
	for( size_t i = 0; i < nScopes; i++ ) {
		LexicalScope* pScope = m_allScopes[ i ];
		VmApi::StorePointerWithValue( array.fields + i, ToOop( pScope->BuildTempMapEntry() ) );
	}
	return arrayPointer;
}

///////////////////////////////////

//==========================================
// Compiler entry points (exported functions)
//==========================================

// Because of a Visual C++ bug, imported exception filters cannot be called directly, as
// a GPF occurs if the filter species that the handler should be run.
static int DolphinExceptionFilter( LPEXCEPTION_POINTERS info )
{
	return VmApi::CallbackExceptionFilter( info );
}

// Compile a string of source as a method in the context of a particular Behavior
ObjectPtr Compiler::CompileForClass( Oop compilerOop, const char* szSource, ObjectPtr aClass, CompilerFlags flags, Oop notifier )
{
	// Check argument types are correct
	if( !VmApi::IsBehavior( ToOop( aClass ) ) || szSource == nullptr )
		return Nil();

	ObjectPtr resultPointer = Nil();
	int crtFlag;
	__try {
		crtFlag = _CrtSetDbgFlag( _CRTDBG_REPORT_FLAG );
		_CrtSetDbgFlag( crtFlag /*| _CRTDBG_CHECK_ALWAYS_DF */ );

		__try {
			ObjectPtr methodPointer = CompileForClassHelper( (LPUTF8) szSource, compilerOop, notifier, aClass, static_cast<CompilerFlags>( flags ) );

			resultPointer = VmApi::NewArray( 3 );
			StVarObject& result = *(StVarObject*) GetObj( resultPointer );

			VmApi::StorePointerWithValue( &( result.fields[ 0 ] ), ToOop( methodPointer ) );

			if( WantTextMap() )
				VmApi::StorePointerWithValue( &( result.fields[ 1 ] ), ToOop( GetTextMapObject() ) );

			if( WantTempsMap() )
				VmApi::StorePointerWithValue( &( result.fields[ 2 ] ), ToOop( GetTempsMapObject() ) );
		} __except( DolphinExceptionFilter( GetExceptionInformation() ) ) {
			// Unwind may occur if user catches CompilerNotification and doesn't resume it (for example)
		}
	} __finally {
		_CrtSetDbgFlag( crtFlag );
	}

	return resultPointer;
}

// Compile an expression (i.e. source outside a method)
ObjectPtr Compiler::CompileForEval( Oop compilerOop, const char* szSource, ObjectPtr aClass, ObjectPtr aWorkspacePool, CompilerFlags flags, Oop notifier )
{
	// Check argument types are correct
	if( !VmApi::IsBehavior( ToOop( aClass ) ) || szSource == nullptr )
		return Nil();

	ObjectPtr resultPointer = Nil();

	wchar_t* prevLocale = nullptr;
	__try {
		prevLocale = _wsetlocale( LC_ALL, L"C" );
		if( prevLocale[ 0 ] == L'C' && prevLocale[ 1 ] == 0 )
			prevLocale = nullptr;
		else
			prevLocale = _wcsdup( prevLocale );

		__try {
			ObjectPtr methodPointer = CompileForEvaluationHelper( (LPUTF8) szSource, compilerOop, notifier, aClass, aWorkspacePool, static_cast<CompilerFlags>( flags ) );

			resultPointer = VmApi::NewArray( 3 );
			StVarObject& result = *(StVarObject*) GetObj( resultPointer );

			VmApi::StorePointerWithValue( &( result.fields[ 0 ] ), ToOop( methodPointer ) );

			if( WantTextMap() )
				VmApi::StorePointerWithValue( &( result.fields[ 1 ] ), ToOop( GetTextMapObject() ) );

			if( WantTempsMap() )
				VmApi::StorePointerWithValue( &( result.fields[ 2 ] ), ToOop( GetTempsMapObject() ) );
		} __except( DolphinExceptionFilter( GetExceptionInformation() ) ) {
			// Unwind may occur if user catches CompilerNotification and doesn't resume it (for example)
		}
	} __finally {
		if( prevLocale != nullptr ) {
			_wsetlocale( LC_ALL, prevLocale );
			free( prevLocale );
		}
	}

	return resultPointer;
}

//=======================
// Compiler notification
//=======================

// May very well throw SE_VMCALLBACKUNWIND if the Notification is trapped and handled
// We let this propagate up to the outer handler in the main compiler entry points, so
// that the entire compilation is unwound (which will match the behaviour on the Smalltalk
// side).
Oop Compiler::Notification( int code, const TextRange& range, std::span<const Oop> extras )
{
	ObjectPtr argsPointer = VmApi::NewArray( 10 );
	StVarObject& args = *(StVarObject*) GetObj( argsPointer );
	args.fields[ 0 ] = IntegerObjectOf( code );
	args.fields[ 1 ] = IntegerObjectOf( LineNo() );

	args.fields[ 2 ] = IntegerObjectOf( static_cast<intptr_t>( range.m_start ) );
	args.fields[ 3 ] = IntegerObjectOf( static_cast<intptr_t>( range.m_stop ) );
	textpos_t offset = TextOffset();
	args.fields[ 4 ] = IntegerObjectOf( static_cast<intptr_t>( offset ) );

	ObjectPtr sourceString = NewUtf8String( Text() );
	VmApi::StorePointerWithValue( &args.fields[ 5 ], ToOop( sourceString ) );

	LPUTF8 selector = m_selector.c_str();
	if( selector ) {
		ObjectPtr sel = NewUtf8String( selector );
		VmApi::StorePointerWithValue( &args.fields[ 6 ], ToOop( sel ) );
	} else
		args.fields[ 6 ] = ToOop( Nil() );

	VmApi::StorePointerWithValue( &args.fields[ 7 ], ToOop( m_class ) );
	Oop notifier = m_notifier == ToOop( Nil() ) ? m_compilerObject : m_notifier;
	VmApi::StorePointerWithValue( &args.fields[ 8 ], notifier );

	ObjectPtr oopExtras = VmApi::NewArray( extras.size() );
	VmApi::StorePointerWithValue( &args.fields[ 9 ], ToOop( oopExtras ) );
	StVarObject& arrayExtras = *(StVarObject*) GetObj( oopExtras );
	for( size_t i = 0; i < extras.size(); i++ ) {
		_ASSERTE( extras[ i ] != 0 );
		VmApi::StorePointerWithValue( &arrayExtras.fields[ i ], extras[ i ] );
	}

	Oop result = VmApi::PerformWith( m_compilerObject, WellKnownObject( WellKnown::compilerNotificationCallback ), ToOop( argsPointer ) );
	VmApi::RemoveReference( result );
	return result;
}

void Compiler::ReportError( int code, const TextRange& range, std::span<const Oop> extras )
{
	m_ok = false;
	if( !WantSyntaxCheckOnly() ) {
		if( !( m_flags & CompilerFlags::Boot ) ) {
			_ASSERTE( m_compilerObject && m_notifier );
			Notification( code, range, extras );
		} else {
			std::u8string erroneousText = GetTextRange( range );
			fprintf(
				stdout,
				"ERROR %d in %s>>%s line %d,(%Id..%Id): %s\n\r",
				code,
				(LPCSTR) ClassName().c_str(),
				(LPCSTR) m_selector.c_str(),
				LineNo(),
				range.m_start,
				range.m_stop,
				(LPCSTR) erroneousText.c_str() );
			fprintf( stdout, (LPCSTR) Text() );
		}
	}
}

void Compiler::Warning( ParseWarning warning, Oop extra )
{
	Warning( ThisTokenRange(), warning, extra );
}

void Compiler::Warning( const TextRange& range, ParseWarning warning, Oop extra )
{
	Warning( range, warning, std::span<const Oop>( &extra, extra != 0 ? 1 : 0 ) );
}

void Compiler::Warning( const TextRange& range, ParseWarning warning, std::span<const Oop> extras )
{
	if( !WantSyntaxCheckOnly() ) {
		if( !( m_flags & CompilerFlags::Boot ) ) {
			_ASSERTE( m_compilerObject );
			Notification( static_cast<int>( warning ), range, extras );
		} else {
			char buf[ 1024 ];
			VERIFY( wsprintfA( buf, "WARNING %s>>%s line %d: %d\n", ClassName().c_str(), m_selector.c_str(), LineNo(), static_cast<int>( warning ) ) >= 0 );
			OutputDebugStringA( buf );
			//((CIstApp*)AfxGetApp())->OutputErrorStringToCurrentDoc(buf);
			OutputDebugStringA( (LPCSTR) Text() );
			OutputDebugStringA( "\n\r" );
		}
	}
}

void Compiler::InternalError( const char* szFile, int Line, const TextRange& range, const char* szFormat, ... )
{
	va_list args;
	va_start( args, szFormat );

	int nBuf;
	char szBuffer[ 1024 ];
	nBuf = _vsnprintf_s( szBuffer, sizeof( szBuffer ), szFormat, args );
	_ASSERTE( nBuf < sizeof( szBuffer ) ); // Output truncated as it was > sizeof(szBuffer)
	va_end( args );

	OutputDebugStringA( szBuffer );
	OutputDebugStringA( "\n\r" );

	CompileError( range, ParseError::Internal );
}

/******************************************************************************
 *
 * Closure related temp scoping
 *
 ******************************************************************************/

TempVarDecl* Compiler::DeclareTemp( const std::u8string& strName, const TextRange& range )
{
	TempVarDecl* pNewVar = new TempVarDecl( strName, range );
	m_pCurrentScope->AddTempDecl( pNewVar, this );
	return pNewVar;
}

void Compiler::PopScope( textpos_t textStop )
{
	_ASSERTE( m_pCurrentScope != nullptr );
	m_pCurrentScope->SetTextStop( textStop );
	m_pCurrentScope = m_pCurrentScope->Outer();
}

void Compiler::PushNewScope( textpos_t textStart, bool bOptimized )
{
	textpos_t start = textStart < textpos_t::start ? ThisTokenRange().m_start : textStart;
	LexicalScope* pNewScope = new LexicalScope( m_pCurrentScope, start, bOptimized );
	m_allScopes.push_back( pNewScope );
	m_pCurrentScope = pNewScope;
	if( m_pCurrentScope->Depth() > MAX_BLOCK_NESTING ) {
		// Note that the error range is just the first char of the scope (block), which is
		// not terribly satisfactory, but at this stage we don't know where the block ends
		// and encountering this error in practice is extremely unlikely (who writes
		// methods with 255 nested blocks?)
		CompileError( TextRange( start, start ), ParseError::BlockNestingTooDeep );
	}
}

void Compiler::PushOptimizedScope( textpos_t textStart )
{
	PushNewScope( textStart, true );
}

ip_t Compiler::GenTempRefInstruction( OpCode instruction, TempVarRef* pRef )
{
	unsigned scopeDepth = pRef->EstimatedDistance();
	_ASSERTE( scopeDepth <= UINT8_MAX );
	ip_t pos = GenInstructionExtended( instruction, static_cast<uint8_t>( scopeDepth ) );
	// Placeholder for index (not yet known)
	GenData( 0 );
	m_bytecodes[ pos ].m_pVarRef = pRef;

	return pos;
}

size_t Compiler::GenPushCopiedValue( TempVarDecl* pDecl )
{
	size_t index = pDecl->Index();
	_ASSERTE( index != -1 );
	size_t bytesGenerated = 0;

	switch( pDecl->VarType() ) {
	case TempVarType::Unaccessed:
		InternalError(
			__FILE__,
			__LINE__,
			pDecl->Range(),
			"Unaccessed copied value '%s'",
			pDecl->Name().c_str() );
		break;

	case TempVarType::Copy:	  // Copies are pushed back on the stack on block activation
	case TempVarType::Stack:  // A stack variable accessed only from its local scope
	case TempVarType::Copied: // This is the type of a stack variable that has been copied
	{
		ip_t insertedAt;
		if( index < NumShortPushTemps ) {
			insertedAt = GenInstruction( OpCode::ShortPushTemp, static_cast<uint8_t>( index ) );
			bytesGenerated = 1;
		} else {
			insertedAt = GenInstructionExtended( OpCode::PushTemp, static_cast<uint8_t>( index ) );
			bytesGenerated = 2;
		}

#ifdef _DEBUG
		// This fake temp ref is only needed for diagnostic purposes (the refs having been processed already)
		TempVarRef* pVarRef = pDecl->Scope()->AddTempRef( pDecl, VarRefType::Read, pDecl->Range() );
		m_bytecodes[ insertedAt ].m_pVarRef = pVarRef;
#endif
		break;
	}

	case TempVarType::Shared:
		InternalError(
			__FILE__,
			__LINE__,
			pDecl->Range(),
			"Can't copy shared temp '%s'",
			pDecl->Name().c_str() );
		break;

	default:
		__assume( false );
		break;
	}

	return bytesGenerated;
}
