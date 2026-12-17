// TempVarRef.cpp: class TempVarRef, a reference to an argument or temporary
// variable from some scope.

#include "pch.h"
#include "Environment.h"
#include "VmApi.h"
#include "TempVarRef.h"
#include "Compiler.h"

TempVarRef::TempVarRef( LexicalScope* pScope, TempVarDecl* pDecl, VarRefType refType, const TextRange& range ) :
	m_pScope( pScope ), m_pDecl( pDecl ), m_refType( refType ), m_range( range )
{
}

void TempVarRef::MergeRefIntoDecl( Compiler* pCompiler )
{
	Decl()->MergeRef( this, pCompiler );
}

unsigned TempVarRef::EstimatedDistance() const
{
	// Note that this will be an overestimate until the optimized scopes have been
	// unlinked.
	return RealScope()->Depth() - Decl()->Scope()->Depth();
}

unsigned TempVarRef::ActualDistance() const
{
	LexicalScope* pScope = RealScope();
	return pScope->GetActualDistance( Decl()->Scope() );
}

VarRefType TempVarRef::RefType() const
{
	return m_refType;
}

void TempVarRef::SetRefType( VarRefType refType )
{
	_ASSERTE( refType >= m_refType );
	m_refType = refType;
}

TempVarDecl* TempVarRef::Decl() const
{
	return m_pDecl;
}

void TempVarRef::SetDecl( TempVarDecl* pDecl )
{
	m_pDecl = pDecl;
}

TempVarType TempVarRef::VarType() const
{
	return m_pDecl->VarType();
}

LexicalScope* TempVarRef::Scope() const
{
	return m_pScope;
}

LexicalScope* TempVarRef::RealScope() const
{
	return m_pScope->RealScope();
}

const std::u8string& TempVarRef::Name() const
{
	return Decl()->Name();
}

const TextRange& TempVarRef::Range() const
{
	return m_range;
}

bool TempVarRef::IsShared() const
{
	return VarType() == TempVarType::Shared;
}

bool TempVarRef::IsStack() const
{
	return Decl()->IsStack();
}
