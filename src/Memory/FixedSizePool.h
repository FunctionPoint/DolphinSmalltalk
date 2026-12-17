#pragma once

// FixedSizePool.h: a pool of memory chunks of one size (FixedSizePool.cpp),
// which ObjectHeap uses for the smallest objects. The free chunks are linked
// through their first word. A pool takes its memory a page at a time from a
// list of free pages that all the pools share; a page is never given back to
// that list.

#include "StObject.h"

class alignas( 8 ) FixedSizePool
{
public:
	POBJECT Allocate();
	void Deallocate( POBJECT pChunk );

	// Set the size of the chunks, before the pool is first used
	void SetChunkSize( size_t chunkSize );

	// Forget the chunks, whose memory ReleasePages frees
	void Reset();

	// The pages shared by all the pools
	static void InitializePages();
	static void ReleasePages();

#ifdef _DEBUG
	size_t ChunkSize() const;
	size_t PageCount() const;
	size_t FreeCount() const;
	// Is the chunk on one of the pool's pages?
	bool Includes( const void* pChunk ) const;
	// Are all the free chunks on the pool's pages?
	bool IsValid() const;
	// The number of blocks of pages allocated for all the pools
	static size_t AllocationCount();
#endif

private:
	struct Link {
		Link* next;
	};

	void MoreChunks();
	static void MorePages();
	static uint8_t* AllocatePage();

	Link* m_pFreeChunks = nullptr;
	size_t m_chunkSize = 0;
#ifdef _DEBUG
	void** m_pages = nullptr;
	size_t m_pageCount = 0;
#endif

	static Link* m_pFreePages;
	static void** m_pAllocations; // The blocks of pages, to free them
	static size_t m_allocationCount;
};
