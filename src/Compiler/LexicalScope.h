#pragma once

// LexicalScope.h: what the compiler knows about a method's scopes and
// temporaries while it compiles. A LexicalScope is the method or one of its
// blocks (optimised, inlined blocks included), with its arguments and
// temporaries, its range of instructions and of source text, and what it needs
// at run time (self, an outer context, a far return), which decides whether a
// block is clean. A TempVarDecl declares an argument or temporary, and a
// TempVarRef is a read or write of one from some scope; from them the compiler
// works out where each temporary lives (on the stack, copied into a block, or
// shared in a context) and its index. TempVarDecl and TempVarRef are in
// TempVarDecl.h and TempVarRef.h.

#include "ObjectLayouts.h"
#include "Bytecode.h"
#include "TextRange.h"
#include "TempVarDecl.h"
#include "TempVarRef.h"

#include <vector>
#include <map>

#define TEMPORARY_LIMIT 255	// maximum number of temporaries permitted (ditto)
#define MAX_BLOCK_NESTING 255 // maximum depth to which blocks (actually contexts) can be nested

class Compiler;

typedef std::vector<TempVarDecl*> DeclList;
typedef std::map<std::u8string, TempVarDecl*> DeclMap;
typedef std::vector<TempVarRef*> RefList;
typedef std::map<std::u8string, RefList> RefListMap;
typedef std::vector<Oop> OopVector;

typedef size_t tempcount_t;
typedef size_t argcount_t;

class LexicalScope
{
public:
	LexicalScope( LexicalScope* pOuter, textpos_t nStart, bool bOptimized );
	~LexicalScope();

	void BeOptimizedBlock();
	void BeEmptyBlock();
	void ArgumentAdded( TempVarDecl* pArg );
	unsigned GetActualDistance( LexicalScope* pDeclScope ) const;
	void MarkNeedsSelf();
	void MarkFarReturner();
	void SetReferencesOuterTempsIn( LexicalScope* pDeclScope );
	void MaybeSetInitialIp( ip_t ip );
	void IncrementIps();

	/////////////////////////////////////////////////////////////////
	// Searching

	TempVarDecl* FindTempDecl( const std::u8string& );

	////////////////////////////////////////////////////////////////
	// Operations

	void RenameTemporary( tempcount_t, const std::u8string&, const TextRange& );
	TempVarDecl* CopyTemp( TempVarDecl* pTemp, Compiler* );
	TempVarRef* AddTempRef( TempVarDecl*, VarRefType, const TextRange& );
	void CopyTemps( Compiler* );
	void AllocTempIndices( Compiler* );
	void PropagateOuterRequirements();
	void AddTempDecl( TempVarDecl* pDecl, Compiler* );
	void PatchOptimized( Compiler* );
	void PatchBlockLiteral( ObjectPtr oteMethod );

	ObjectPtr BuildTempMapEntry() const;

	/////////////////////////////////////////////////////////////////
	// Accessing

	tempcount_t CopiedValuesCount() const;
	tempcount_t StackTempCount() const;
	tempcount_t TempCount() const;
	argcount_t ArgumentCount() const;
	tempcount_t SharedTempsCount() const;

	LexicalScope* Outer() const;
	LexicalScope* RealOuter() const;

	// Answer the nearest real (non-optimized) scope. If the scope
	// is itself unoptimized, then this will be the receiver. The
	// actual scope is the scope in which any variables declared in the
	// receiver will actually be allocated.
	LexicalScope* RealScope() const;

	DeclList& CopiedTemps();
	tempcount_t StackSize() const;
	unsigned Depth() const;
	unsigned LogicalDepth() const;

	const TextRange& Range() const;
	void SetTextStop( textpos_t stop );

	ip_t InitialIp() const;
	void SetInitialIp( ip_t ip );
	ip_t FinalIp() const;
	void SetFinalIp( ip_t ip );
	intptr_t CodeLength() const;

	void SetCleanBlockLiteral( ObjectPtr block );
	StBlockClosure* Block();

	/////////////////////////////////////////////////////////////////
	// Testing

	bool HasFarReturn() const;
	bool NeedsSelf() const;
	bool NeedsOuter() const;
	bool IsOptimizedBlock() const;
	bool IsEmptyBlock() const;
	bool IsInBlock() const;
	bool IsBlock() const;

	// Clean blocks can be allocated statically as they don't close over any
	// of their creation time environment and don't contain a ^-return
	bool IsCleanBlock() const;

private:
	LexicalScope();
	LexicalScope( const LexicalScope& );

	void PropagateNeedsSelf();
	void PropagateFarReturn();
	void AddVisibleDeclsTo( DeclMap& ) const;
	void AddSharedDeclsTo( DeclMap& allSharedDecls ) const;
	void CopyDownOptimizedDecls( Compiler* );

	void SetOuter( LexicalScope* pOuter );

	LexicalScope* m_pOuter;

	DeclList m_tempVarDecls;
	RefListMap m_tempVarRefs;
	DeclList m_copiedTemps;

	TextRange m_textRange; // Range of text this scope represents

	argcount_t m_nArgs;
	tempcount_t m_nStackSize;
	tempcount_t m_nSharedTemps;
	ip_t m_initialIp;
	ip_t m_finalIp;

	ObjectPtr m_oteBlockLiteral;

	// Flags
	bool m_bIsEmptyBlock;	  // An empty block
	bool m_bIsOptimizedBlock; // Set if scope is for an optimized (inlined) block, i.e. has no run-time representation
	bool m_bHasFarReturn;	  // Set if scope, or an enclosed scope, contains a FarReturn instruction
	bool m_bRefersToSelf;	  // Set if scope refers directly or indirectly to receiver
	bool m_bRefsOuterTemps;	  // Set if scope refers to shared temps from outer contexts
};
