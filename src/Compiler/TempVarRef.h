#pragma once

// TempVarRef.h: class TempVarRef, a read or write of an argument or temporary
// variable (its TempVarDecl) from some scope, with the reference's source
// range. Merging the references into their declarations decides where each
// temporary lives. The scopes are in LexicalScope.h.

#include "TempVarDecl.h"
#include "TextRange.h"

class LexicalScope;
class Compiler;

class TempVarRef
{
public:
	TempVarRef( LexicalScope* pScope, TempVarDecl* pDecl, VarRefType refType, const TextRange& range );

	/////////////////////////////////////////////
	// Operations

	void MergeRefIntoDecl( Compiler* pCompiler );

	//////////////////////////////////////////////
	// Accessing

	unsigned EstimatedDistance() const;
	unsigned ActualDistance() const;

	VarRefType RefType() const;
	void SetRefType( VarRefType refType );

	TempVarDecl* Decl() const;
	void SetDecl( TempVarDecl* pDecl );

	TempVarType VarType() const;
	LexicalScope* Scope() const;
	LexicalScope* RealScope() const;
	const std::u8string& Name() const;
	const TextRange& Range() const;

	//////////////////////////////////////////////
	// Testing

	bool IsShared() const;
	bool IsStack() const;

private:
	LexicalScope* m_pScope;
	TempVarDecl* m_pDecl;
	VarRefType m_refType;
	TextRange m_range;
};
