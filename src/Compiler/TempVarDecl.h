#pragma once

// TempVarDecl.h: class TempVarDecl, the compiler's declaration of an argument
// or temporary variable of a method or block: its name and source range, the
// scope that declares it, how it is accessed (TempVarType, VarRefType) and so
// where it lives, and its index. A declaration copied into a block for a
// copied temporary refers to the outer declaration it copies (Outer). The
// scopes and references are in LexicalScope.h.

#include "EnumHelpers.h"
#include "TextRange.h"

enum class TempVarType {
	Unaccessed = 0, // Temp variable which is not accessed at all
	Stack,			// Temp variable accessed only from local scope (or optimized blocks)
	Copied,			// Temp variable which is closed over, but only read after closure
	Shared,			// Temp variable which is written after being closed over
	Copy,			// Temp variable decl created to represent a copied temp in the closure
};

enum class VarRefType {
	Unknown = 0,
	Read = 1,
	Write = 2,
	ReadWrite = 3
};
ENABLE_BITMASK_OPERATORS( VarRefType )

class LexicalScope;
class TempVarRef;
class Compiler;

class TempVarDecl
{
public:
	TempVarDecl( const std::u8string& strName, const TextRange& range );
	TempVarDecl( const TempVarDecl& s );

	// Operations
	void MergeRef( const TempVarRef*, Compiler* pCompiler );
	void BeReadOnly();
	void MarkInvisible();

	/////////////////////////
	// Accessing

	TempVarType VarType() const;
	void SetVarType( TempVarType varType );

	VarRefType RefType() const;

	size_t Index() const;
	void SetIndex( size_t index );

	const std::u8string& Name() const;
	void SetName( const std::u8string& strName );

	LexicalScope* Scope() const;
	void SetScope( LexicalScope* pScope );

	LexicalScope* ActualScope() const;

	TempVarDecl* Outer() const;
	void SetOuter( TempVarDecl* pOuter );

	const TextRange& Range() const;
	void SetRange( const TextRange& range );

	TempVarDecl* ActualDecl() const;

	// Testing
	bool IsArgument() const;
	void SetIsArgument( bool bIsArgument );

	bool IsStack() const;
	bool IsReferenced() const;
	bool IsVisible() const;
	bool IsReadOnly() const;

private:
	std::u8string m_strName;
	TextRange m_range;
	LexicalScope* m_pScope;
	TempVarType m_varType;
	VarRefType m_refType;
	TempVarDecl* m_pOuter;
	size_t m_nIndex;

	bool m_bInvisible; // Not visible in this scope (used for real declarations of temps in optimized blocks)
	bool m_bIsArgument;
	bool m_bIsReadOnly;
};
