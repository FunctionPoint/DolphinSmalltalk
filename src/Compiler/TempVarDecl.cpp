// TempVarDecl.cpp: class TempVarDecl, the compiler's declaration of an
// argument or temporary variable.

#include "pch.h"
#include "Environment.h"
#include "VmApi.h"
#include "TempVarDecl.h"
#include "Compiler.h"

TempVarDecl::TempVarDecl( const std::u8string& strName, const TextRange& range ) :
	m_strName( strName ), m_pScope( nullptr ), m_range( range ),
	m_varType( TempVarType::Unaccessed ), m_refType( VarRefType::Unknown ), m_pOuter( nullptr ),
	m_nIndex( -1 ),
	m_bInvisible( false ), m_bIsArgument( false ), m_bIsReadOnly( false )
{
}

TempVarDecl::TempVarDecl( const TempVarDecl& s ) :
	m_strName( s.m_strName ), m_pScope( s.m_pScope ),
	m_varType( s.m_varType ), m_refType( s.m_refType ),
	m_pOuter( const_cast<TempVarDecl*>( &s ) ), m_nIndex( -1 ),
	m_bInvisible( false ), m_bIsArgument( false ), m_bIsReadOnly( true )
{
}

void TempVarDecl::MergeRef( const TempVarRef* pRef, Compiler* pCompiler )
{
	// Important thing is distance between the actual scope of the reference, and
	// the declaring scope of the temp. This would be simple were it not for the
	// optimized/inlined blocks, since the declaring scope would always be the
	// scope of the original declaration. By the time we get here, however,
	// the temps declared in optimized scopes will have been moved into their
	// nearest enclosing real scope. We still need to use the actual scope of
	// the ref., however, in case it is a ref. from an optimized scope.
	_ASSERTE( Outer() == nullptr );
	_ASSERTE( pRef->Decl()->ActualDecl() == this );
	// Decl's should have been promoted out of optimized scopes by now to nearest enclosing real scope
	_ASSERTE( !m_pScope->IsOptimizedBlock() );

	if( pCompiler->IsInteractive() && m_refType == VarRefType::Unknown && pRef->RefType() == VarRefType::Read && !IsReadOnly() )
		pCompiler->Warning( pRef->Range(), ParseWarning::ReadBeforeWritten );

	m_refType = m_refType | pRef->RefType();

	LexicalScope* pRefScope = pRef->RealScope();

	if( m_pScope == pRefScope ) {
		// Reference to a locally declared variable

		switch( m_varType ) {
		case TempVarType::Unaccessed:
			// Currently unaccessed, so promote to accessed in local scope
			m_varType = TempVarType::Stack;
			break;

		case TempVarType::Copied:
			// Already referenced from a nested scope. If this reference
			// is to write to the variable, then we must promote the temp
			// into a shared variable so the nested scope can see the new
			// value if it is a captured block. Note that write references
			// may be made to "arguments" if they are the args to optimized
			// (inlined) blocks, such as a #to:do:. These are not treated
			// as promoting the variable to shared.
			if( pRef->RefType() > VarRefType::Read && !m_bIsReadOnly )
				m_varType = TempVarType::Shared;
			break;

		case TempVarType::Shared:
			// Already the most generate type of temp, so nothing to do
		case TempVarType::Stack:
			// Already accessed in local scope
			break;

		default:
			__assume( false );
			_ASSERTE( false );
			break;
		};
	} else {
		// Reference to a temp from an outer scope

		switch( m_varType ) {
		case TempVarType::Copied:
			// Already referenced from a nested scope. If this reference
			// is to write to the variable, then we must promote the temp
			// into a shared variable
		case TempVarType::Unaccessed:
		case TempVarType::Stack:
			// Currently unaccessed, or local only.
			if( pRef->RefType() > VarRefType::Read )
				m_varType = TempVarType::Shared;
			else
				m_varType = TempVarType::Copied;
			break;

		case TempVarType::Shared:
			// Already a full shared temp
			break;

		default:
			__assume( false );
			_ASSERTE( false );
			break;
		};
	}
}

void TempVarDecl::BeReadOnly()
{
	m_bIsReadOnly = true;
}

void TempVarDecl::MarkInvisible()
{
	m_bInvisible = true;
}

TempVarType TempVarDecl::VarType() const
{
	return m_varType;
}

void TempVarDecl::SetVarType( TempVarType varType )
{
	m_varType = varType;
}

VarRefType TempVarDecl::RefType() const
{
	return m_refType;
}

size_t TempVarDecl::Index() const
{
	return m_varType == TempVarType::Copy || Outer() == nullptr
			   ? m_nIndex
			   : Outer()->Index();
}

void TempVarDecl::SetIndex( size_t index )
{
	_ASSERTE( m_varType == TempVarType::Copy || Outer() == nullptr );
	m_nIndex = index;
}

const std::u8string& TempVarDecl::Name() const
{
	return m_strName;
}

void TempVarDecl::SetName( const std::u8string& strName )
{
	m_strName = strName;
}

LexicalScope* TempVarDecl::Scope() const
{
	return m_pScope;
}

void TempVarDecl::SetScope( LexicalScope* pScope )
{
	m_pScope = pScope;
}

LexicalScope* TempVarDecl::ActualScope() const
{
	return ActualDecl()->Scope();
}

TempVarDecl* TempVarDecl::Outer() const
{
	return m_pOuter;
}

void TempVarDecl::SetOuter( TempVarDecl* pOuter )
{
	m_pOuter = pOuter;
}

const TextRange& TempVarDecl::Range() const
{
	return m_range;
}

void TempVarDecl::SetRange( const TextRange& range )
{
	m_range = range;
}

TempVarDecl* TempVarDecl::ActualDecl() const
{
	TempVarDecl* pDecl = const_cast<TempVarDecl*>( this );
	while( pDecl->m_pOuter != nullptr )
		pDecl = pDecl->m_pOuter;

	return pDecl;
}

bool TempVarDecl::IsArgument() const
{
	return m_bIsArgument;
}

void TempVarDecl::SetIsArgument( bool bIsArgument )
{
	m_bIsArgument = bIsArgument;
	if( bIsArgument )
		BeReadOnly();
}

bool TempVarDecl::IsStack() const
{
	switch( m_varType ) {
	case TempVarType::Copy:
		//			break;
	case TempVarType::Stack:
	case TempVarType::Copied:
		return true;
	case TempVarType::Unaccessed:
		return m_bIsReadOnly;
	case TempVarType::Shared:
	default:
		break;
	}
	return false;
}

bool TempVarDecl::IsReferenced() const
{
	return m_varType != TempVarType::Unaccessed || m_bIsReadOnly;
}

bool TempVarDecl::IsVisible() const
{
	return !m_bInvisible;
}

bool TempVarDecl::IsReadOnly() const
{
	return m_bIsReadOnly;
}
