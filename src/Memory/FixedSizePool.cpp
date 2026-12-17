/******************************************************************************

	File: FixedSizePool.cpp

	Description:

	Pools of memory chunks of one size (class FixedSizePool, FixedSizePool.h)

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "FixedSizePool.h"
#include "ObjectMemory.h"
#include "ExecutionTrace.h"

FixedSizePool::Link* FixedSizePool::m_pFreePages;
void** FixedSizePool::m_pAllocations;
size_t FixedSizePool::m_allocationCount;

POBJECT FixedSizePool::Allocate()
{
	if( !m_pFreeChunks ) {
		MoreChunks();
		ASSERT( m_pFreeChunks );
		_ASSERTE( IsValid() );
	}
	Link* pChunk = m_pFreeChunks;
	m_pFreeChunks = pChunk->next;

#ifdef _DEBUG
	if( _crtDbgFlag & _CRTDBG_CHECK_ALWAYS_DF )
		assert( IsValid() );
	memset( &pChunk->next, 0xCD, sizeof( pChunk->next ) );
#endif

	return reinterpret_cast<POBJECT>( pChunk );
}

void FixedSizePool::Deallocate( POBJECT p )
{
#ifdef _DEBUG
	assert( Includes( p ) );
	if( _crtDbgFlag & _CRTDBG_CHECK_ALWAYS_DF )
		assert( IsValid() );
	memset( p, 0xCD, m_chunkSize );
#endif

	Link* pChunk = reinterpret_cast<Link*>( p );
	pChunk->next = m_pFreeChunks;
	m_pFreeChunks = pChunk;
}

void FixedSizePool::SetChunkSize( size_t chunkSize )
{
	// The links between the free chunks must be aligned
	ASSERT( chunkSize % sizeof( Link ) == 0 );
	ASSERT( chunkSize >= sizeof( Link ) );
	m_chunkSize = chunkSize;
}

void FixedSizePool::Reset()
{
#ifdef _DEBUG
	free( m_pages );
	m_pages = nullptr;
	m_pageCount = 0;
#endif
	m_pFreeChunks = nullptr;
}

///////////////////////////////////////////////////////////////////////////////
// Getting more memory

// Take another page for the pool. Not inlined, because Allocate is inlined into
// the functions that create objects, and rarely needs this.
__declspec( noinline ) void FixedSizePool::MoreChunks()
{
	constexpr size_t nOverhead = 0; // 12;
	constexpr size_t nBlockSize = ObjectMemory::PageSize - nOverhead;
	const size_t nChunks = nBlockSize / m_chunkSize;

	uint8_t* pStart = AllocatePage();

#ifdef _DEBUG
	if( abs( ExecutionTrace::Level() ) > 0 ) {
		tracelock lock( Trace() );
		Trace() << L"FixedSizePool(" << this
				<< L" new page @ " << pStart
				<< L" (" << m_pageCount << L" pages of "
				<< nChunks << " chunks of "
				<< m_chunkSize << " bytes, total waste "
				<< m_pageCount * ( nBlockSize - ( nChunks * m_chunkSize ) ) << L')' << std::endl;
	}
	memset( pStart, 0xCD, nBlockSize );
#else
	// We don't know whether the chunks are to contain zeros or nils, so we don't bother to init the space
#endif

	uint8_t* pLast = &pStart[ ( nChunks - 1 ) * m_chunkSize ];

#ifdef _DEBUG
	// ASSERT that pLast is correct by causing a GPF if it isn't!
	memset( static_cast<uint8_t*>( pLast ), 0xCD, m_chunkSize );
#endif

	const size_t chunkSize = m_chunkSize; // Loop invariant
	for( uint8_t* p = pStart; p < pLast; p += chunkSize )
		reinterpret_cast<Link*>( p )->next = reinterpret_cast<Link*>( p + chunkSize );

	reinterpret_cast<Link*>( pLast )->next = 0;
	m_pFreeChunks = reinterpret_cast<Link*>( pStart );

#ifdef _DEBUG
	m_pageCount++;
	m_pages = static_cast<void**>( realloc( m_pages, m_pageCount * sizeof( void* ) ) );
	m_pages[ m_pageCount - 1 ] = pStart;
#endif
}

uint8_t* FixedSizePool::AllocatePage()
{
	if( !m_pFreePages ) {
		MorePages();
		ASSERT( m_pFreePages );
	}

	Link* pPage = m_pFreePages;
	m_pFreePages = pPage->next;

	return reinterpret_cast<uint8_t*>( pPage );
}

void FixedSizePool::MorePages()
{
	const size_t nPages = ObjectMemory::AllocationGranularity / ObjectMemory::PageSize;
	UNREFERENCED_PARAMETER( nPages );
	ASSERT( ObjectMemory::PageSize * nPages == ObjectMemory::AllocationGranularity );

	uint8_t* pStart = static_cast<uint8_t*>( ::VirtualAlloc( NULL, ObjectMemory::AllocationGranularity, MEM_COMMIT, PAGE_READWRITE ) );
	if( pStart ) {
		// Put the allocation (64k) into the allocation list so we can free it later
		{
			m_allocationCount++;
			m_pAllocations = static_cast<void**>( realloc( m_pAllocations, m_allocationCount * sizeof( void* ) ) );
			m_pAllocations[ m_allocationCount - 1 ] = pStart;
		}

		// We don't know whether the chunks are to contain zeros or nils, so we don't bother to init the space
#ifdef _DEBUG
		memset( pStart, 0xCD, ObjectMemory::AllocationGranularity );
#endif

		uint8_t* pLast = pStart + ObjectMemory::AllocationGranularity - ObjectMemory::PageSize;

#ifdef _DEBUG
		// ASSERT that pLast is correct by causing a GPF if it isn't!
		memset( reinterpret_cast<uint8_t*>( pLast ), 0xCD, ObjectMemory::PageSize );
#endif

		for( uint8_t* p = pStart; p < pLast; p += ObjectMemory::PageSize )
			reinterpret_cast<Link*>( p )->next = reinterpret_cast<Link*>( p + ObjectMemory::PageSize );

		reinterpret_cast<Link*>( pLast )->next = 0;
		m_pFreePages = reinterpret_cast<Link*>( pStart );
	} else {
		::RaiseException( STATUS_NO_MEMORY, EXCEPTION_NONCONTINUABLE, 0, NULL ); // Fatal - we must exit Dolphin
	}
}

void FixedSizePool::InitializePages()
{
	m_pFreePages = nullptr;
	m_pAllocations = nullptr;
	m_allocationCount = 0;
}

void FixedSizePool::ReleasePages()
{
	const size_t loopEnd = m_allocationCount;
	for( size_t i = 0; i < loopEnd; i++ )
		VERIFY( ::VirtualFree( m_pAllocations[ i ], 0, MEM_RELEASE ) );

	free( m_pAllocations );
	m_pFreePages = nullptr;
	m_pAllocations = nullptr;
	m_allocationCount = 0;
}

#ifdef _DEBUG

///////////////////////////////////////////////////////////////////////////////
// Checks and statistics

size_t FixedSizePool::ChunkSize() const
{
	return m_chunkSize;
}

size_t FixedSizePool::PageCount() const
{
	return m_pageCount;
}

size_t FixedSizePool::AllocationCount()
{
	return m_allocationCount;
}

size_t FixedSizePool::FreeCount() const
{
	Link* pChunk = m_pFreeChunks;
	size_t tally = 0;
	while( pChunk ) {
		tally++;
		pChunk = pChunk->next;
	}
	return tally;
}

bool FixedSizePool::Includes( const void* pChunk ) const
{
	const size_t loopEnd = m_pageCount;
	for( size_t i = 0; i < loopEnd; i++ ) {
		void* pPage = m_pages[ i ];
		if( pChunk >= pPage && static_cast<const uint8_t*>( pChunk ) <= ( static_cast<uint8_t*>( pPage ) + ObjectMemory::PageSize ) )
			return true;
	}
	return false;
}

bool FixedSizePool::IsValid() const
{
	Link* pChunk = m_pFreeChunks;
	while( pChunk ) {
		if( !Includes( pChunk ) )
			return false;
		pChunk = pChunk->next;
	}
	return true;
}

#endif
