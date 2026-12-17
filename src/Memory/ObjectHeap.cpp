/******************************************************************************

	File: ObjectHeap.cpp

	Description:

	The memory that holds the objects' bodies (class ObjectHeap, ObjectHeap.h)

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectHeap.h"
#include "ObjectMemory.h"
#include "StVirtualObject.h"

using namespace St;

HANDLE ObjectHeap::m_hHeap;
FixedSizePool ObjectHeap::m_pools[ PoolCount ];

// The address of all blocks of no bytes, in the constant space
// (ConstantSpace.cpp)
extern "C" Object emptyObj;

#ifdef _DEBUG
size_t ObjectHeap::m_largeAllocated;
size_t ObjectHeap::m_largeFreed;
size_t ObjectHeap::m_smallAllocated;
size_t ObjectHeap::m_smallFreed;
#endif

void ObjectHeap::Initialize()
{
	static_assert( PoolGranularity % sizeof( Oop ) == 0 );

	FixedSizePool::InitializePages();
	for( size_t i = 0; i < PoolCount; i++ )
		m_pools[ i ].SetChunkSize( i * PoolGranularity + MinPooledSize );

	// Terminate leaves the heap in place, to be used again
	if( !m_hHeap ) {
		m_hHeap = ::HeapCreate( HEAP_NO_SERIALIZE | HEAP_GENERATE_EXCEPTIONS, InitialPages * ObjectMemory::PageSize, 0 );
		if( !m_hHeap )
			::RaiseException( STATUS_NO_MEMORY, EXCEPTION_NONCONTINUABLE, 0, NULL );
	}
}

void ObjectHeap::Terminate()
{
	for( FixedSizePool& pool : m_pools )
		pool.Reset();
	FixedSizePool::ReleasePages();

	Compact();
}

///////////////////////////////////////////////////////////////////////////////
// Small blocks

FixedSizePool& ObjectHeap::PoolForSize( size_t size )
{
	auto nPool = ( ObjectMemory::RoundUp( size, PoolGranularity ) - MinPooledSize ) / PoolGranularity;
	ASSERT( nPool < PoolCount );
	__assume( nPool < PoolCount );
	ASSERT( nPool * PoolGranularity + MinPooledSize >= size );
	return m_pools[ nPool ];
}

POBJECT ObjectHeap::AllocateSmall( size_t size )
{
#ifdef _DEBUG
	++m_smallAllocated;
#endif

	ASSERT( size <= MaxSmallSize );
	return size <= MaxPooledSize
			   ? ( size == 0
					   ? &emptyObj
					   : // Use chunk pools, which are fast but can cause memory fragmentation
					   PoolForSize( size ).Allocate() )
			   : static_cast<POBJECT>( ::HeapAlloc( m_hHeap, 0, size ) );
}

void ObjectHeap::FreeSmall( POBJECT pBlock, size_t size )
{
#ifdef _DEBUG
	++m_smallFreed;
#endif

	ASSERT( size <= MaxSmallSize );
	if( size <= MaxPooledSize ) {
		if( pBlock != &emptyObj )
			PoolForSize( size ).Deallocate( pBlock );
	} else {
		::HeapFree( m_hHeap, 0, pBlock );
	}
}

///////////////////////////////////////////////////////////////////////////////
// Large blocks

// The size is the exception's one parameter, as it is when HeapAlloc raises it
void ObjectHeap::RaiseNoMemory( size_t size )
{
	const ULONG_PTR parameter = size;
	::RaiseException( STATUS_NO_MEMORY, 0, 1, &parameter );
}

POBJECT ObjectHeap::AllocateLarge( size_t size )
{
	if( size > Ote::MaxSize )
		RaiseNoMemory( size );

	POBJECT pBlock = static_cast<POBJECT>( ::HeapAlloc( m_hHeap, 0, size ) );
#ifdef _DEBUG
	++m_largeAllocated;
	memset( pBlock, 0xCD, size );
#endif
	return pBlock;
}

POBJECT ObjectHeap::ReallocateLarge( POBJECT pBlock, size_t newSize )
{
#ifdef _DEBUG
	for( const FixedSizePool& pool : m_pools )
		ASSERT( !pool.Includes( pBlock ) );
#endif

	if( newSize > Ote::MaxSize )
		RaiseNoMemory( newSize );

	return static_cast<POBJECT>( ::HeapReAlloc( m_hHeap, 0, pBlock, newSize ) );
}

void ObjectHeap::FreeLarge( POBJECT pBlock )
{
#ifdef _DEBUG
	++m_largeFreed;
#endif

	::HeapFree( m_hHeap, 0, pBlock );
}

///////////////////////////////////////////////////////////////////////////////
// Virtual blocks

POBJECT ObjectHeap::AllocateVirtual( size_t maxBytes, size_t initialBytes )
{
	if( maxBytes > Ote::MaxSize )
		RaiseNoMemory( maxBytes );

	size_t reserveBytes = ObjectMemory::RoundUp( maxBytes + ObjectMemory::PageSize, ObjectMemory::AllocationGranularity );
	ASSERT( reserveBytes % ObjectMemory::AllocationGranularity == 0 );
	void* pReservation = ::VirtualAlloc( NULL, reserveBytes, MEM_RESERVE, PAGE_NOACCESS );
	if( pReservation ) {

#ifdef _DEBUG
		// Let's see whether we got the rounding correct!
		MEMORY_BASIC_INFORMATION mbi;
		VERIFY( ::VirtualQuery( pReservation, &mbi, sizeof( mbi ) ) == sizeof( mbi ) );
		ASSERT( mbi.AllocationBase == pReservation );
		ASSERT( mbi.BaseAddress == pReservation );
		ASSERT( mbi.AllocationProtect == PAGE_NOACCESS );
		//	ASSERT(mbi.Protect == PAGE_NOACCESS);
		ASSERT( mbi.RegionSize == reserveBytes );
		ASSERT( mbi.State == MEM_RESERVE );
		ASSERT( mbi.Type == MEM_PRIVATE );
#endif

		// We expect the initial byte size to be a integral number of pages, and it must also take account
		// of the virtual allocation overhead
		initialBytes = ObjectMemory::RoundUp( initialBytes + sizeof( VirtualObjectHeader ), ObjectMemory::PageSize );
		ASSERT( initialBytes % ObjectMemory::PageSize == 0 );

		// Note that VirtualAlloc initializes the committed memory to zeroes.
		VirtualObjectHeader* pLocation = static_cast<VirtualObjectHeader*>( ::VirtualAlloc( pReservation, initialBytes, MEM_COMMIT, PAGE_READWRITE ) );
		if( pLocation ) {

#ifdef _DEBUG
			// Let's see whether we got the rounding correct!
			VERIFY( ::VirtualQuery( pLocation, &mbi, sizeof( mbi ) ) == sizeof( mbi ) );
			ASSERT( mbi.AllocationBase == pLocation );
			ASSERT( mbi.BaseAddress == pLocation );
			ASSERT( mbi.AllocationProtect == PAGE_NOACCESS );
			ASSERT( mbi.Protect == PAGE_READWRITE );
			ASSERT( mbi.RegionSize == initialBytes );
			ASSERT( mbi.State == MEM_COMMIT );
			ASSERT( mbi.Type == MEM_PRIVATE );
#endif

			// Use first slot to hold the maximum size for the object
			pLocation->SetMaxAllocation( maxBytes );
			return reinterpret_cast<POBJECT>( pLocation + 1 );
		}

		::VirtualFree( pReservation, 0, MEM_RELEASE );
	}

	RaiseNoMemory( reserveBytes );
	return nullptr;
}

void ObjectHeap::FreeVirtual( POBJECT pBlock )
{
	::VirtualFree( static_cast<VirtualObject*>( pBlock )->Header(), 0, MEM_RELEASE );
}

///////////////////////////////////////////////////////////////////////////////
// Compacting

void ObjectHeap::Compact()
{
	CompactSmallBlocks();

	_heapmin();
}

void ObjectHeap::CompactSmallBlocks()
{
	::HeapCompact( m_hHeap, 0 );
}

#ifdef _DEBUG

///////////////////////////////////////////////////////////////////////////////
// Checks and statistics

void ObjectHeap::TraceCounts()
{
	TraceFormatted(
		L"Small Allocated %u, freed %u, large allocated %u, freed %u\n",
		m_smallAllocated, m_smallFreed, m_largeAllocated, m_largeFreed );
	m_largeAllocated = m_largeFreed = m_smallAllocated = m_smallFreed = 0;
}

ObjectHeap::PoolTotals ObjectHeap::DumpPools()
{
	Trace()
		<< std::endl
		<< L"Pool Statistics:" << std::endl
		<< L"------------------" << std::endl
		<< std::dec
		<< PoolCount << L" pools in the interval ("
		<< m_pools[ 0 ].ChunkSize() << L" to: "
		<< m_pools[ PoolCount - 1 ].ChunkSize() << L" by: "
		<< PoolGranularity << L')' << std::endl
		<< std::endl;

	PoolTotals totals;
	for( size_t i = 0; i < PoolCount; i++ ) {
		size_t nSize = m_pools[ i ].ChunkSize();
		size_t perPage = ObjectMemory::PageSize / nSize;
		size_t wastePerPage = ObjectMemory::PageSize - ( perPage * nSize );
		size_t nPages = m_pools[ i ].PageCount();
		size_t nChunks = perPage * nPages;
		size_t waste = nPages * wastePerPage;
		size_t nFree = m_pools[ i ].FreeCount();
		TRACE(
			L"%d: size %d, %d objects on %d pgs (%d per pg, %d free), waste %d (%d per page)\n",
			i, nSize, nChunks - nFree, nPages, perPage, nFree, waste, wastePerPage );
		totals.chunks += nChunks;
		totals.pageWaste += waste;
		totals.pages += nPages;
		totals.freeBytes += nFree * nSize;
		totals.freeChunks += nFree;
	}
	totals.allocations = FixedSizePool::AllocationCount();
	return totals;
}

bool ObjectHeap::IncludesSmall( POBJECT pBlock, size_t size )
{
	if( size > MaxPooledSize )
		return ::HeapValidate( m_hHeap, 0, pBlock );
	return size == 0 || PoolForSize( size ).Includes( pBlock );
}

bool ObjectHeap::ArePoolsValid()
{
	for( const FixedSizePool& pool : m_pools )
		if( !pool.IsValid() )
			return false;
	return true;
}

bool ObjectHeap::AreSmallBlocksValid()
{
	return ::HeapValidate( m_hHeap, 0, nullptr );
}

bool ObjectHeap::AreLargeBlocksValid()
{
	return ::HeapValidate( m_hHeap, 0, 0 );
}

#endif
