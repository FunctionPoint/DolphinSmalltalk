/******************************************************************************

	File: ObjectTable.cpp

	Description:

	The object table (class ObjectTable, ObjectTable.h)

	TakeEntry and FreeEntry run for almost every object created and freed, so
	keep #pragma auto_inline( off ) out of this file.

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectTable.h"
#include "ObjectMemory.h"
#include "ErrorReport.h"
#include "FatalExit.h"
#include "RcVm.h"

#include <algorithm>

// Numbers of objects and sizes of the table are answered as SmallIntegers
static_assert( ObjectTable::MaxSizeLimit <= MaxSmallInteger );
// Allocate rounds the maximum size up, which mustn't take it over the limit
static_assert( ObjectTable::MaxSizeLimit % ObjectMemory::AllocationGranularity == 0 );
// The Oop of the end of the largest table, which the free list ends with, fits in
// 32 bits (the first entry's is sizeof( Ote ))
static_assert( ( ObjectTable::MaxSizeLimit + 1 ) * sizeof( Ote ) <= UINT32_MAX );
// That of a table one unit larger wouldn't, so the limit can't be any higher
static_assert( ( ObjectTable::MaxSizeLimit + ObjectMemory::AllocationGranularity + 1 ) * sizeof( Ote ) > UINT32_MAX );

Ote* ObjectTable::m_entries;
size_t ObjectTable::m_size;
size_t ObjectTable::m_maxSize;
Ote* ObjectTable::m_freeList;
#ifdef _DEBUG
size_t ObjectTable::m_freeCount;
#endif

///////////////////////////////////////////////////////////////////////////////
// The table's memory

bool ObjectTable::Allocate( size_t maxSize, size_t size )
{
	assert( maxSize <= MaxSizeLimit );
	maxSize = ObjectMemory::RoundUp( maxSize, ObjectMemory::AllocationGranularity );
	void* const pReserved = ::VirtualAlloc( nullptr, maxSize * sizeof( Ote ), MEM_RESERVE, PAGE_NOACCESS );
	if( !pReserved ) {
		ErrorReport::Report( IDP_OT_RESERVE_FAIL, maxSize );
		return false;
	}

	size = ObjectMemory::RoundUp( size, GrowthEntries );
	if( !::VirtualAlloc( pReserved, size * sizeof( Ote ), MEM_COMMIT, PAGE_READWRITE ) ) {
		::VirtualFree( pReserved, 0, MEM_RELEASE );
		ErrorReport::Report( IDP_OT_COMMIT_FAIL, 0, size, maxSize );
		return false;
	}

	m_entries = static_cast<Ote*>( pReserved );
	OopBase::Set( reinterpret_cast<uintptr_t>( m_entries ) - sizeof( Ote ) );
	m_size = size;
	m_maxSize = maxSize;

	InitializeFreeList( NumPermanent );
	LinkFree( m_freeList, End() );
	return true;
}

void ObjectTable::Release()
{
	if( m_entries )
		::VirtualFree( m_entries, 0, MEM_RELEASE );

	m_entries = nullptr;
	m_size = 0;
	m_maxSize = 0;
	m_freeList = nullptr;
}

bool ObjectTable::GrowAt( uintptr_t address )
{
	const uintptr_t end = reinterpret_cast<uintptr_t>( End() );
	if( !m_entries || address < end || address > end + sizeof( Ote ) )
		return false;

	assert( m_freeCount == 0 );
	TRACE( L"OT overflowed at %p (OT next %p, free %p)\n", address, end, m_freeList );

	static_assert( GrowthBytes % ObjectMemory::PageSize == 0 && GrowthBytes == GrowthEntries * sizeof( Ote ) );
	constexpr size_t extraSize = GrowthEntries;

	// The last page can't be used, as there must be a guard page after the table,
	// hence >= rather than >
	if( m_size + extraSize >= m_maxSize ) {
		FatalExit::Raise( IDP_OT_FULL, m_size, extraSize, m_maxSize );
		return false;
	}

	Ote* const firstNew = End();
	if( !::VirtualAlloc( firstNew, GrowthBytes, MEM_COMMIT, PAGE_READWRITE ) ) {
		FatalExit::Raise( IDP_OT_COMMIT_FAIL, m_size, extraSize, m_maxSize );
		return false;
	}

	// The free list already ends with the first new entry
	m_size += extraSize;
	LinkFree( firstNew, End() );
#ifdef _DEBUG
	m_freeCount += extraSize;
#endif
	TRACE( L"Successfully committed more OT space, size now %u\n", m_size );
	return true;
}

void ObjectTable::Shrink( size_t usedSize )
{
	m_freeList = At( usedSize );

	// Keep the memory up to the next multiple of GrowthEntries, with at least one
	// free entry. If every entry is in use there is nothing to free, and the table
	// grows when the next entry is taken.
	Ote* const end = At( ObjectMemory::RoundUp( usedSize + 1, GrowthEntries ) );
	if( end < End() ) {
		::VirtualFree( end, reinterpret_cast<uintptr_t>( End() ) - reinterpret_cast<uintptr_t>( end ), MEM_DECOMMIT );
		m_size = end - m_entries;
	}

	assert( std::all_of( m_freeList, End(), []( const Ote& ote ) { return ote.IsFree(); } ) );
	LinkFree( m_freeList, End() );
#ifdef _DEBUG
	m_freeCount = End() - m_freeList;
#endif
}

///////////////////////////////////////////////////////////////////////////////
// The free list

Ote* ObjectTable::TakeEntry()
{
	__assume( m_freeList != nullptr );

	Ote* ote = m_freeList;
	// This causes the access violation if there are no free entries. It must
	// come before any change, as it is repeated once the table has grown.
	m_freeList = NextFree( ote );

	ASSERT( ote->IsFree() );
#ifdef _DEBUG
	assert( m_freeCount > 0 );
	m_freeCount--;
#endif
	return ote;
}

void ObjectTable::FreeEntry( Ote* ote )
{
	assert( ote->m_count == 0 );
	assert( !ote->IsFree() );
	ote->BeFree();
	AddFree( ote );
}

void ObjectTable::InitializeFreeList( size_t usedSize )
{
	m_freeList = At( usedSize );
#ifdef _DEBUG
	m_freeCount = m_size - usedSize;
#endif
}

void ObjectTable::AddFree( Ote* ote )
{
	assert( ote->IsFree() );
	SetNextFree( ote, m_freeList );
	m_freeList = ote;
#ifdef _DEBUG
	m_freeCount++;
#endif
}

size_t ObjectTable::CountFree()
{
	size_t count = 0;
	const Ote* const end = End();
	for( const Ote* ote = m_freeList; ote < end; ote = NextFree( ote ) )
		count++;
	return count;
}

#ifdef _DEBUG

// Set in the links between free entries, to check that they are links
static constexpr uintptr_t FreeLinkFlag = 0x8000000000000000;

Ote* ObjectTable::NextFree( const Ote* ote )
{
	assert( ote->IsFree() );
	const uintptr_t link = reinterpret_cast<uintptr_t>( ote->m_location );
	assert( link & FreeLinkFlag );
	Ote* next = reinterpret_cast<Ote*>( link & ~FreeLinkFlag );
	assert( next >= Begin() && next <= End() );
	return next;
}

void ObjectTable::SetNextFree( Ote* ote, const Ote* next )
{
	ote->m_location = reinterpret_cast<POBJECT>( reinterpret_cast<uintptr_t>( next ) | FreeLinkFlag );
}

#else

Ote* ObjectTable::NextFree( const Ote* ote )
{
	return reinterpret_cast<Ote*>( ote->m_location );
}

void ObjectTable::SetNextFree( Ote* ote, const Ote* next )
{
	ote->m_location = reinterpret_cast<POBJECT>( const_cast<Ote*>( next ) );
}

#endif

void ObjectTable::LinkFree( Ote* first, const Ote* end )
{
	for( Ote* ote = first; ote < end; ote++ ) {
		ote->BeFree();
		SetNextFree( ote, ote + 1 );
	}
}

///////////////////////////////////////////////////////////////////////////////
// Properties

Ote* ObjectTable::At( size_t index )
{
	return m_entries + index;
}

Ote* ObjectTable::Begin()
{
	return m_entries;
}

Ote* ObjectTable::End()
{
	return m_entries + m_size;
}

size_t ObjectTable::Size()
{
	return m_size;
}

size_t ObjectTable::MaxSize()
{
	return m_maxSize;
}

bool ObjectTable::IsPermanent( const Ote* ote )
{
	ASSERT( !IsIntegerObject( ote ) );
	return ote < At( NumPermanent );
}

#ifdef _DEBUG
bool ObjectTable::Includes( const Ote* ote )
{
	return ote >= Begin() && ote < End() &&
		   ( reinterpret_cast<uintptr_t>( ote ) - reinterpret_cast<uintptr_t>( Begin() ) ) % sizeof( Ote ) == 0;
}

bool ObjectTable::IsFreeListValid()
{
	return m_freeCount == CountFree();
}
#endif
