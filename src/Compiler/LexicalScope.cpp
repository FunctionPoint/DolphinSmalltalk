// LexicalScope.cpp: class LexicalScope (LexicalScope.h), the compiler's record
// of a method or block, with its arguments and temporaries.

#include "pch.h"
#include "Environment.h"
#include "VmApi.h"
#include "LexicalScope.h"
#include "Compiler.h"

LexicalScope::LexicalScope( LexicalScope* pOuter, textpos_t nStart, bool bOptimized ) :
	m_pOuter( pOuter ),
	m_nArgs( 0 ), m_nStackSize( 0 ), m_nSharedTemps( 0 ),
	m_initialIp( ip_t::npos ), m_finalIp( ip_t::npos ),
	m_bIsEmptyBlock( false ), m_bIsOptimizedBlock( bOptimized ), m_bHasFarReturn( false ),
	m_bRefersToSelf( false ), m_bRefsOuterTemps( false ),
	m_textRange( nStart, textpos_t::npos ), m_oteBlockLiteral( nullptr )
{
}

LexicalScope::~LexicalScope()
{
	// Delete decls
	{
		const size_t count = m_tempVarDecls.size();
		for( size_t i = 0; i < count; i++ ) {
			TempVarDecl* pDecl = m_tempVarDecls[ i ];
			delete pDecl;
		}
	}

	// Delete TempVarRefs
	{
		RefListMap::iterator loopEnd = m_tempVarRefs.end();
		for( RefListMap::iterator it = m_tempVarRefs.begin(); it != loopEnd; it++ ) {
			RefList& refs = ( *it ).second;
			const size_t listEnd = refs.size();
			for( size_t i = 0; i < listEnd; i++ )
				delete refs[ i ];
		}
	}
}

void LexicalScope::BeEmptyBlock()
{
	m_bIsEmptyBlock = true;
}

void LexicalScope::ArgumentAdded( TempVarDecl* pArg )
{
	pArg->SetIsArgument( true );
	pArg->SetIndex( m_nArgs++ );
}

unsigned LexicalScope::GetActualDistance( LexicalScope* pDeclScope ) const
{
	const LexicalScope* pScope = RealScope();
	unsigned distance = 0;
	while( pScope != pDeclScope ) {
		_ASSERTE( pScope != nullptr );
		pScope = pScope->Outer();
		if( pScope->SharedTempsCount() != 0 ) {
			_ASSERTE( !pScope->IsOptimizedBlock() );
			distance++;
			_ASSERTE( distance <= MAX_BLOCK_NESTING );
		}
	}

	return distance;
}

void LexicalScope::MarkNeedsSelf()
{
	m_bRefersToSelf = true;
}

void LexicalScope::MarkFarReturner()
{
	if( HasFarReturn() )
		return;

	m_bHasFarReturn = true;
	LexicalScope* outer = Outer();
	if( outer != nullptr )
		outer->MarkFarReturner();
}

void LexicalScope::SetReferencesOuterTempsIn( LexicalScope* pDeclScope )
{
	// This flag is only applicable to block scopes, and must be propagated
	// up to the outermost block as each block in the chain will need a
	LexicalScope* pScope = this;
	while( pScope != pDeclScope ) {
		pScope->m_bRefsOuterTemps = true;
		pScope = pScope->Outer();
		_ASSERTE( pScope != nullptr );
	}
}

void LexicalScope::MaybeSetInitialIp( ip_t ip )
{
	if( InitialIp() == ip_t::npos ) {
		SetInitialIp( ip );
		// If an optimized block, such as a repeat loop, may need to chain out
		// to the outer scope so that cases such as the following are handled
		// correctly: [[.,..] repeat] value
		if( IsOptimizedBlock() )
			Outer()->MaybeSetInitialIp( ip );
	}
}

void LexicalScope::IncrementIps()
{
	if( m_initialIp != ip_t::npos ) {
		_ASSERTE( m_finalIp != ip_t::npos );
		++m_initialIp;
		++m_finalIp;

		// If associated with a clean block, we need to update it's initialIp too
		// Note that the initialIp of the block is 1-based, whereas the m_initialIp
		// of this object is zero-based.
		// StBlockClosure* pBlock = GetBlock();
		// if (pBlock != nullptr)
		//{
		//	_ASSERTE(IntegerValueOf(pBlock->initialIp) == m_initialIp);
		//	pBlock->initialIp = IntegerObjectOf(m_initialIp + 1);
		//}
	}
}

tempcount_t LexicalScope::CopiedValuesCount() const
{
	return static_cast<tempcount_t>( m_copiedTemps.size() );
}

tempcount_t LexicalScope::StackTempCount() const
{
	return m_nStackSize - ArgumentCount() - CopiedValuesCount();
}

tempcount_t LexicalScope::TempCount() const
{
	return static_cast<tempcount_t>( m_tempVarDecls.size() );
}

argcount_t LexicalScope::ArgumentCount() const
{
	return m_nArgs;
}

tempcount_t LexicalScope::SharedTempsCount() const
{
	_ASSERTE( !IsOptimizedBlock() || m_nSharedTemps == 0 );
	return m_nSharedTemps;
}

LexicalScope* LexicalScope::Outer() const
{
	return m_pOuter;
}

LexicalScope* LexicalScope::RealOuter() const
{
	return Outer()->RealScope();
}

LexicalScope* LexicalScope::RealScope() const
{
	LexicalScope* pScope = const_cast<LexicalScope*>( this );
	while( pScope != nullptr && pScope->IsOptimizedBlock() )
		pScope = pScope->Outer();

	return pScope;
}

DeclList& LexicalScope::CopiedTemps()
{
	return m_copiedTemps;
}

tempcount_t LexicalScope::StackSize() const
{
	return m_nStackSize;
}

unsigned LexicalScope::Depth() const
{
	unsigned depth = 0;
	const LexicalScope* current = this;
	const LexicalScope* outer;
	while( ( outer = current->Outer() ) != nullptr ) {
		if( !current->IsOptimizedBlock() )
			depth++;
		current = outer;
	}
	return depth;
}

unsigned LexicalScope::LogicalDepth() const
{
	unsigned depth = 0;
	const LexicalScope* current = this;
	const LexicalScope* outer;
	while( ( outer = current->Outer() ) != nullptr ) {
		depth++;
		current = outer;
	}
	return depth;
}

const TextRange& LexicalScope::Range() const
{
	return m_textRange;
}

void LexicalScope::SetTextStop( textpos_t stop )
{
	m_textRange.m_stop = stop;
}

ip_t LexicalScope::InitialIp() const
{
	return m_initialIp;
}

void LexicalScope::SetInitialIp( ip_t ip )
{
	_ASSERTE( ip >= ip_t::zero );
	m_initialIp = ip;
}

ip_t LexicalScope::FinalIp() const
{
	return m_finalIp;
}

void LexicalScope::SetFinalIp( ip_t ip )
{
	if( m_finalIp < ip ) {
		m_finalIp = ip;
		if( Outer() != nullptr )
			Outer()->SetFinalIp( ip );
	}
}

intptr_t LexicalScope::CodeLength() const
{
	return m_initialIp == ip_t::npos ? 0 : static_cast<intptr_t>( m_finalIp - m_initialIp + 1 );
}

void LexicalScope::SetCleanBlockLiteral( ObjectPtr block )
{
	m_oteBlockLiteral = block;
}

StBlockClosure* LexicalScope::Block()
{
	return m_oteBlockLiteral ? reinterpret_cast<StBlockClosure*>( GetObj( m_oteBlockLiteral ) ) : nullptr;
}

bool LexicalScope::HasFarReturn() const
{
	return m_bHasFarReturn;
}

bool LexicalScope::NeedsSelf() const
{
	return m_bRefersToSelf;
}

bool LexicalScope::NeedsOuter() const
{
	return HasFarReturn() || m_bRefsOuterTemps;
}

bool LexicalScope::IsOptimizedBlock() const
{
	return m_bIsOptimizedBlock;
}

bool LexicalScope::IsEmptyBlock() const
{
	return m_bIsEmptyBlock && ArgumentCount() == 0;
}

bool LexicalScope::IsInBlock() const
{
	return Outer() != nullptr && ( !IsOptimizedBlock() || Outer()->IsInBlock() );
}

bool LexicalScope::IsBlock() const
{
	return Outer() != nullptr && !IsOptimizedBlock();
}

bool LexicalScope::IsCleanBlock() const
{
	return IsBlock() && !NeedsSelf() && !NeedsOuter() && SharedTempsCount() == 0 && CopiedValuesCount() == 0;
}

void LexicalScope::SetOuter( LexicalScope* pOuter )
{
	m_pOuter = pOuter;
}

TempVarDecl* LexicalScope::FindTempDecl( const std::u8string& strName )
{
	LexicalScope* pScope = this;
	do {
		// Note that we must search the declarations in reverse, as there may be same named
		// argument, or an optimized scope may define an overriding temp name that is added
		// to this during final patching up of temps/blocks, and we must always pick up that
		// one when copying temps from this scope.
		DeclList::reverse_iterator loopEnd = pScope->m_tempVarDecls.rend();
		for( DeclList::reverse_iterator it = pScope->m_tempVarDecls.rbegin(); it != loopEnd; it++ ) {
			TempVarDecl* pDecl = ( *it );
			if( pDecl->Name() == strName )
				return pDecl;
		}
		pScope = pScope->Outer();
	} while( pScope != nullptr );

	return nullptr;
}

void LexicalScope::PropagateFarReturn()
{
	if( HasFarReturn() ) {
		LexicalScope* pOuter = Outer();
		// Outer scope cannot be null in the case of a block
		_ASSERTE( pOuter != nullptr );
		do {
			pOuter->m_bHasFarReturn = true;
			pOuter = pOuter->Outer();
		} while( pOuter != nullptr );
	}
}

void LexicalScope::PropagateNeedsSelf()
{
	if( NeedsSelf() ) {
		LexicalScope* pOuter = Outer();
		// Outer scope cannot be null in the case of a block
		while( pOuter != nullptr ) {
			pOuter->m_bRefersToSelf = true;
			pOuter = pOuter->Outer();
		}
	}
}

void LexicalScope::PropagateOuterRequirements()
{
	PropagateFarReturn();
	PropagateNeedsSelf();
}

TempVarDecl* LexicalScope::CopyTemp( TempVarDecl* pTemp, Compiler* pCompiler )
{
	_ASSERTE( pTemp->VarType() == TempVarType::Copied );
	_ASSERTE( pTemp->ActualDecl() == pTemp );

	LexicalScope* pScope = pTemp->Scope();
	if( pScope == this )
		// This is the declaring scope already
		return pTemp;

	LexicalScope* outer = RealOuter();
	_ASSERTE( outer != nullptr );

	// Temps should never be copied into optimized blocks, as they have no
	// runtime representation, but we do need to update the reference
	TempVarDecl* pNewVar;
	if( IsOptimizedBlock() ) {
		pNewVar = outer->CopyTemp( pTemp, pCompiler );
	} else {
		// First we must see if it has already been copied into this scope,
		// perhaps when processing a preceeding nested scope
		const size_t declCount = m_tempVarDecls.size();
		for( size_t i = 0; i < declCount; i++ ) {
			TempVarDecl* pDecl = m_tempVarDecls[ i ];
			if( pDecl->ActualDecl() == pTemp )
				return pDecl;
		}

		pNewVar = new TempVarDecl( *pTemp );
		_ASSERTE( pNewVar->VarType() == TempVarType::Copied );
		// Hmmm, do we want to do this. Means can only find true decl by searching
		// up, though that may not matter.
		pNewVar->SetScope( this );

		// We must recursively copy into any enclosing scopes
		pNewVar->SetOuter( outer->CopyTemp( pTemp, pCompiler ) );

		pNewVar->SetVarType( TempVarType::Copy );
		pNewVar->SetIndex( m_copiedTemps.size() );
		m_copiedTemps.push_back( pNewVar );

		m_tempVarDecls.push_back( pNewVar );
		if( m_tempVarDecls.size() > TEMPORARY_LIMIT )
			pCompiler->CompileError( pTemp->Range(), ParseError::TooManyTemps );
	}

	// We must update any ref in this scope to use the new local declaration
	RefList& refs = m_tempVarRefs[ pTemp->Name() ];
	const size_t refcount = refs.size();
	for( size_t i = 0; i < refcount; i++ ) {
		TempVarRef* pRef = refs[ i ];
		if( pRef->Decl() == pTemp )
			pRef->SetDecl( pNewVar );
		// else already copied
	}

	return pNewVar;
}

// Create new declarations for any temps that need to be copied
// into this scope, recursing up through outer scopes ensuring
// that the variable is copied into all of those too
void LexicalScope::CopyTemps( Compiler* pCompiler )
{
	// Note that some temps may already have been copied into this scope if they were copied
	// into nested scopes. However these will have a declaration that marks them as a copy,
	// and so will not be copied again.

	const RefListMap::const_iterator loopEnd = m_tempVarRefs.end();
	for( RefListMap::const_iterator it = m_tempVarRefs.begin(); it != loopEnd; it++ ) {
		const RefList& refs = ( *it ).second;
		if( refs.size() < 1 )
			continue;

		TempVarDecl* pDecl = refs[ 0 ]->Decl();
		_ASSERTE( !pDecl->Scope()->IsOptimizedBlock() );
		if( pDecl->VarType() == TempVarType::Copied ) {
			LexicalScope* pDeclScope = pDecl->Scope();
			if( pDeclScope == this ) {
				// Reached its declaring scope
				_ASSERTE( pDecl->Outer() == nullptr );
			} else
				CopyTemp( pDecl, pCompiler );
		}
	}
}

void LexicalScope::CopyDownOptimizedDecls( Compiler* pCompiler )
{
	LexicalScope* pActualScope = RealScope();
	_ASSERTE( pActualScope != this );
	_ASSERTE( m_bIsOptimizedBlock );

	const size_t count = m_tempVarDecls.size();
	for( size_t i = 0; i < count; i++ ) {
		TempVarDecl* pDecl = m_tempVarDecls[ i ];
		_ASSERTE( pDecl->Scope() == this );
		_ASSERTE( pDecl->Outer() == nullptr );

		TempVarDecl* pNewVar = new TempVarDecl( *pDecl );
		m_tempVarDecls[ i ] = pNewVar;

		_ASSERTE( pDecl->Outer() == nullptr );
		_ASSERTE( pNewVar->Outer() == pDecl );
		pDecl->MarkInvisible();
		pActualScope->AddTempDecl( pDecl, pCompiler );
	}
}

// We have to move the variable declarations in optimized scopes out to the nearest
// unoptimized scope. This is necessary because the variables must be allocated in that
// scope since the optimized scope has no runtime representation. In order to be able
// to maintain the temp map correctly, however, we replace the moved decl with a copy
// that includes all the information needed for the temp map. However this decl will not
// be referenced by any of the references in the scope, which will still be pointing at
// the old (moved) decl.
void LexicalScope::PatchOptimized( Compiler* pCompiler )
{
	// This is an appropriate time to propagate out the far return flag, since
	// any optimized blocks will have been inlined.
	PropagateOuterRequirements();

	if( IsOptimizedBlock() )
		CopyDownOptimizedDecls( pCompiler );
}

// Allocate slots for all temps declared in this scope. Temps are one of three types
//	1) Stack
//	2) Copied
//	3) Shared
// The last two types are both allocated in the context associated with the scope.
// The copied values must appear first, and so the indices for these have already
// been allocated when the temps were copied down. Note that we are able to ignore
// any unaccessed temps, and so these carry no runtime overhead.
void LexicalScope::AllocTempIndices( Compiler* pCompiler )
{
	_ASSERTE( m_nStackSize == 0 );
	_ASSERTE( m_nSharedTemps == 0 );
	// All temps in optimized blocks must be allocated in the nearest enclosing unoptimized scope
	_ASSERTE( !IsOptimizedBlock() );

	const tempcount_t nCopiedValues = CopiedValuesCount();
	// We must allow sufficient space for the copied values before the other temps
	m_nStackSize = m_nArgs + nCopiedValues;
	const size_t count = m_tempVarDecls.size();
	for( size_t i = 0; i < count; i++ ) {
		TempVarDecl* pDecl = m_tempVarDecls[ i ];
		if( pDecl->IsArgument() ) {
			_ASSERTE( pDecl->Index() != -1 && pDecl->Index() < m_nArgs );
		} else {
			switch( pDecl->VarType() ) {
			case TempVarType::Unaccessed:
				if( pDecl->IsReadOnly() )
					pDecl->SetIndex( m_nStackSize++ );
				else {
					// Unaccessed temp, issue a warning, but don't allocate any space
					if( pCompiler->IsInteractive() )
						pCompiler->Warning( pDecl->Range(), ParseWarning::UnreferencedTemp );
					continue;
				}
				break;

			case TempVarType::Stack:
			case TempVarType::Copied:
				pDecl->SetIndex( m_nStackSize++ );
				break;

			case TempVarType::Copy:
				_ASSERTE( pDecl->Index() != static_cast<size_t>( -1 ) && pDecl->Index() < nCopiedValues );
				_ASSERTE( pDecl->Outer() != nullptr );
				pDecl->SetIndex( pDecl->Index() + m_nArgs );
				break;

			case TempVarType::Shared:
				pDecl->SetIndex( m_nSharedTemps++ );
				break;

			default:
				__assume( false );
				_ASSERTE( false );
				break;
			}

			VarRefType refType = pDecl->RefType();
			switch( refType ) {
			case VarRefType::Read: // Read, not written
				if( pCompiler->IsInteractive() && !pDecl->IsReadOnly() ) {
					// Would be better to report this on the first such read, but we'd need to search for it.
					// The in-image parser does this anyway, so not worth the effort
					pCompiler->Warning( pDecl->Range(), ParseWarning::ReadNotWritten );
				}
				break;

			case VarRefType::Write: // Written, not read
				if( pCompiler->IsInteractive() ) {
					// As above, better reported on the first write, but not worth it for the same reasons.
					pCompiler->Warning( pDecl->Range(), ParseWarning::WrittenNotRead );
				}
				break;

			case VarRefType::Unknown:	// Unreferenced
			case VarRefType::ReadWrite: // Normal
			default:
				break;
			}
		}
	}
}

TempVarRef* LexicalScope::AddTempRef( TempVarDecl* pDecl, VarRefType refType, const TextRange& range )
{
	TempVarRef* pNewVarRef = new TempVarRef( this, pDecl, refType, range );
	m_tempVarRefs[ pDecl->Name() ].push_back( pNewVarRef );
	return pNewVarRef;
}

void LexicalScope::AddSharedDeclsTo( DeclMap& allSharedDecls ) const
{
	LexicalScope* outer = Outer();
	if( outer != nullptr )
		outer->AddSharedDeclsTo( allSharedDecls );

	const DeclList::const_iterator end = this->m_tempVarDecls.end();
	for( DeclList::const_iterator it = this->m_tempVarDecls.begin(); it != end; it++ ) {
		TempVarDecl* pDecl = *it;
		if( pDecl->VarType() == TempVarType::Shared )
			allSharedDecls[ pDecl->Name() ] = pDecl;
	}
}

// Recursively add all temp declarations that are visible in this scope
// to the map. Note that outer scope is visited before this scope's
// own variables are added, so that temps declared in this scope that
// have the same name as outer temps will correctly "hide" those outer
// temps.
void LexicalScope::AddVisibleDeclsTo( DeclMap& allVisibleDecls ) const
{
	LexicalScope* outer = Outer();

	bool isOptimized = IsOptimizedBlock();
	// Optimized blocks are effectively inlined within their enclosing scope so all temps visible in that scope are implicitly visible in the optimized
	// block. It is convenient in the debugger to see all the declared values in the outer scopes in this case.
	if( isOptimized ) {
		_ASSERTE( outer != nullptr );
		outer->AddVisibleDeclsTo( allVisibleDecls );
	}

	// 	Unoptimized blocks can be stored for later evaluation, so we should only include temps they can actually see - these will be either
	// copied values (which, in effect, become declared locally within the block itself), or arguments (again considered locally declared), or
	// shared variables from outer scopes in the case of full blocks.

	if( m_bRefsOuterTemps ) {
		_ASSERTE( outer != nullptr );
		outer->AddSharedDeclsTo( allVisibleDecls );
	}

	// Now add any locally declared, or copied, temps
	const size_t count = m_tempVarDecls.size();
	for( size_t i = 0; i < count; i++ ) {
		TempVarDecl* pDecl = m_tempVarDecls[ i ];
		TempVarDecl* pRealDecl = isOptimized ? pDecl->Outer() : pDecl;
		if( pDecl->IsVisible() && pRealDecl->IsReferenced() )
			allVisibleDecls[ pDecl->Name() ] = pRealDecl;
	}
}

// The format of a Temp map entry is:
//
//	#(initialIp finalIp #(#("temp1", <temp1Depth>, <temp1Index>) #("temp2"....) ...))
//
// i.e. The outer array is a tuple that describes the scope, the 3rd element of which is
// an array of tuples describing the temps. The temp tuples include the temporary name,
// the depth at which it can be found (0 = stack, 1 = local context, 2 = first outer context, etc)
// and the index of the temp within that stack frame or context.
//
ObjectPtr LexicalScope::BuildTempMapEntry() const
{
	_ASSERTE( m_initialIp != ip_t::npos || CodeLength() == 0 );

	ObjectPtr scopeTuplePointer = VmApi::NewArray( 3 );
	StVarObject& scopeTuple = *(StVarObject*) GetObj( scopeTuplePointer );
	intptr_t ip = static_cast<intptr_t>( m_initialIp ) + 1;
	scopeTuple.fields[ 0 ] = IntegerObjectOf( ip );
	scopeTuple.fields[ 1 ] = IntegerObjectOf( ip + CodeLength() - 1 );

	DeclMap allVisibleDecls;
	AddVisibleDeclsTo( allVisibleDecls );

	size_t numTemps = allVisibleDecls.size();
	ObjectPtr tempsPointer = VmApi::NewArray( numTemps );
	VmApi::StorePointerWithValue( scopeTuple.fields + 2, ToOop( tempsPointer ) );

	StVarObject& temps = *(StVarObject*) GetObj( tempsPointer );

	DeclMap::const_iterator it = allVisibleDecls.begin();
	for( size_t i = 0; i < numTemps; i++, it++ ) {
		_ASSERTE( it != allVisibleDecls.end() );

		TempVarDecl* pDecl = ( *it ).second;
		_ASSERTE( pDecl->IsReadOnly() || pDecl->VarType() != TempVarType::Unaccessed );

		ObjectPtr tempPointer = VmApi::NewArray( 3 );
		VmApi::StorePointerWithValue( temps.fields + i, ToOop( tempPointer ) );

		StVarObject& temp = *(StVarObject*) GetObj( tempPointer );
		VmApi::StorePointerWithValue( temp.fields + 0, ToOop( VmApi::NewUtf8String( reinterpret_cast<LPCSTR>( pDecl->Name().c_str() ) ) ) );

		unsigned nDepth = pDecl->IsStack()
							  ? 0
							  : GetActualDistance( pDecl->Scope() ) + 1;

		VmApi::StorePointerWithValue( temp.fields + 1, IntegerObjectOf( nDepth ) );
		VmApi::StorePointerWithValue( temp.fields + 2, IntegerObjectOf( pDecl->Index() + 1 ) );
	}

	return scopeTuplePointer;
}

void LexicalScope::AddTempDecl( TempVarDecl* pDecl, Compiler* pCompiler )
{
	pDecl->SetScope( this );
	m_tempVarDecls.push_back( pDecl );

	if( m_tempVarDecls.size() > TEMPORARY_LIMIT )
		pCompiler->CompileError( pDecl->Range(), ParseError::TooManyTemps );
}

void LexicalScope::RenameTemporary( tempcount_t temporary, const std::u8string& newName, const TextRange& range )
{
	_ASSERTE( temporary < m_tempVarDecls.size() );
#ifdef _DEBUG
//	TRACE("Renaming temp '%s' (%d..%d) to '%s'\n", m_tempVarDecls[temporary]->GetName().c_str(), range.m_start, range.m_stop, newName.c_str());
#endif
	TempVarDecl* pDecl = m_tempVarDecls[ temporary ];
	_ASSERTE( pDecl != nullptr );
	pDecl->SetName( newName );
	pDecl->SetRange( range );
}

void LexicalScope::PatchBlockLiteral( ObjectPtr oteMethod )
{
	_ASSERTE( IsCleanBlock() );

	if( m_oteBlockLiteral == nullptr ) {
		// Empty block
		_ASSERTE( IsEmptyBlock() );
		return;
	}

	_ASSERTE( CodeLength() > 1 ); // A minimal block must push a value and return requiring at least two bytes

	StBlockClosure& block = *(StBlockClosure*) GetObj( m_oteBlockLiteral );

	// block.outer = nil;
	VmApi::StorePointerWithValue( reinterpret_cast<Oop*>( &block.method ), ToOop( oteMethod ) );

	block.initialIp = IntegerObjectOf( static_cast<intptr_t>( InitialIp() ) + 1 );

	*reinterpret_cast<Oop*>( &block.infoFlags ) = 1;
	_ASSERTE( block.infoFlags.isInteger );
	block.infoFlags.argumentCount = static_cast<uint8_t>( ArgumentCount() );
	block.infoFlags.stackTempsCount = static_cast<uint8_t>( StackTempCount() );
	_ASSERTE( CopiedValuesCount() == 0 );
	_ASSERTE( SharedTempsCount() == 0 );
	_ASSERTE( block.infoFlags.envTempsCount == 0 );

	VmApi::MakeImmutable( ToOop( m_oteBlockLiteral ), true );
}

void LexicalScope::BeOptimizedBlock()
{
	m_bIsOptimizedBlock = true;
	m_bHasFarReturn = false;

	// Any apparent arguments are not really arguments from the point of view of the enclosing scope
	const size_t count = m_tempVarDecls.size();
	for( size_t i = 0; i < count; i++ ) {
		TempVarDecl* pDecl = m_tempVarDecls[ i ];
		pDecl->SetIsArgument( false );
	}
	m_nArgs = 0;
}

// End of LexicalScope class members
///////////////////////////////////////////////////////////////////////////////
