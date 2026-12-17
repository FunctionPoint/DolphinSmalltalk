#pragma once

// ObjectHeap.h: the memory that holds the objects' bodies (ObjectHeap.cpp). It
// knows blocks of memory, not objects: ObjectMemory keeps the object table.
// Blocks come from a Windows heap of the VM's own, except the smallest (up to
// MaxPooledSize bytes), which come from pools of chunks of one size. Virtual
// blocks, for the objects that can grow in place (Spaces::Virtual), such as
// Processes, each have an address range of their own, outside the Windows heap.
// A static class.

#include "FixedSizePool.h"

class ObjectHeap
{
public:
	// The sizes of the chunks in the pools are multiples of this
	static constexpr size_t PoolGranularity = 8;
	// The largest block allocated from a pool
	static constexpr size_t MaxPooledSize = 144;
	// The largest block that AllocateSmall allocates
	static constexpr size_t MaxSmallSize = 0x3f8;

#ifdef _DEBUG
	struct PoolTotals {
		size_t chunks = 0;
		size_t freeChunks = 0;
		size_t freeBytes = 0;
		size_t pages = 0;
		size_t pageWaste = 0; // The bytes left over at the end of the pages
		size_t allocations = 0;
	};
#endif

	static void Initialize();
	// Free the pools' memory. The large and small blocks must be freed before.
	static void Terminate();

	// Allocate and free a small block. FreeSmall needs the size that the block
	// was allocated with. Blocks of no bytes all share one address.
	static POBJECT AllocateSmall( size_t size );
	static void FreeSmall( POBJECT pBlock, size_t size );

	// Allocate, resize and free a large block. Both raise STATUS_NO_MEMORY if
	// there isn't enough memory, or if the size is over Ote::MaxSize.
	static POBJECT AllocateLarge( size_t size );
	static POBJECT ReallocateLarge( POBJECT pBlock, size_t newSize );
	static void FreeLarge( POBJECT pBlock );

	// Allocate and free a virtual block, which follows a VirtualObjectHeader.
	// Address space is reserved for maxBytes, which includes the header, and
	// memory is committed (and zeroed) for the first initialBytes, which don't.
	// Raises STATUS_NO_MEMORY if there isn't enough of either, or if maxBytes is
	// over Ote::MaxSize.
	static POBJECT AllocateVirtual( size_t maxBytes, size_t initialBytes );
	static void FreeVirtual( POBJECT pBlock );

	// Raise STATUS_NO_MEMORY for a block of that size, as the Windows heap does.
	// The interpreter answers it with an OutOfMemoryError.
	static void RaiseNoMemory( size_t size );

	// Give unused memory back to Windows: all of it, or only that of the small
	// blocks
	static void Compact();
	static void CompactSmallBlocks();

#ifdef _DEBUG
	// Trace the number of blocks allocated and freed since the last time
	static void TraceCounts();
	// Trace the state of the pools, and answer their totals
	static PoolTotals DumpPools();

	// Is the block, allocated by AllocateSmall with that size, where it should
	// be?
	static bool IncludesSmall( POBJECT pBlock, size_t size );
	static bool ArePoolsValid();
	static bool AreSmallBlocksValid();
	static bool AreLargeBlocksValid();
#endif

private:
	static constexpr size_t MinPooledSize = PoolGranularity;
	static constexpr size_t PoolCount = ( MaxPooledSize - MinPooledSize ) / PoolGranularity + 1;
	// The initial size of the Windows heap
	static constexpr size_t InitialPages = 2;

	static FixedSizePool& PoolForSize( size_t size );

	// The Windows heap
	static HANDLE m_hHeap;
	static FixedSizePool m_pools[ PoolCount ];

#ifdef _DEBUG
	static size_t m_largeAllocated;
	static size_t m_largeFreed;
	static size_t m_smallAllocated;
	static size_t m_smallFreed;
#endif
};
