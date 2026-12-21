#pragma once

// MethodCache.h: the method cache (MethodCache.cpp), a hash table of the
// methods that recent sends found, keyed on the class the lookup started from
// and the selector. Each key has one slot, and a new entry overwrites whatever
// was there. The cache doesn't count references to the objects it holds, so it
// is flushed whenever they might change or move: when methods are added or
// removed (the image's #flushCache) and when the object table is compacted.

#include "Primitive.h"
#include "OteTypes.h"

class MethodCache
{
public:
	// A cached method and its primitive. The key includes the class the lookup
	// started from: testing the method's own class would miss for every
	// inherited method. Entries are 32 bytes, so that
	// none is in two cache lines.
	struct alignas( 32 ) Entry {
		const SymbolOte* selector;
		const BehaviorOte* classPointer;
		MethodOte* method;
		Primitive::Function primitive;
	};

	static constexpr size_t Size = 4096;

	// The slot for classPointer>>selector, which holds its method if the
	// selector and class match. The hash is the exclusive or of the two object
	// pointers, whose low 5 bits are always zero.
	static Entry* SlotFor( const BehaviorOte* classPointer, const SymbolOte* selector );

	// Cache method, with its primitive, as the method for
	// classPointer>>selector, and answer its entry
	static Entry* Add( const BehaviorOte* classPointer, const SymbolOte* selector, MethodOte* method, Primitive::Function primitive );

	// Empty the cache
	static void Flush();

#ifdef _DEBUG
	// The hit and miss counts, which Flush reports to the debugger output (as
	// does a miss when there have been many)
	static void RecordHit();
	static void RecordMiss();
	static void DumpStats();
#endif

private:
	static Entry m_entries[ Size ];
#ifdef _DEBUG
	static size_t m_hits;
	static size_t m_misses;
#endif
};
