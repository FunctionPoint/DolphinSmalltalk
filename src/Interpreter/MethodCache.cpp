// MethodCache.cpp: class MethodCache (MethodCache.h), the methods that recent
// sends found.

#include "pch.h"
#include "Ist.h"

#include "MethodCache.h"

static_assert( ( MethodCache::Size & ( MethodCache::Size - 1 ) ) == 0, "SlotFor relies on the size being a power of 2" );

MethodCache::Entry MethodCache::m_entries[ Size ];

#ifdef _DEBUG
size_t MethodCache::m_hits = 0;
size_t MethodCache::m_misses = 0;

// A miss reports the counts when there have been this many
static constexpr size_t MaxMisses = 100000;
#endif

MethodCache::Entry* MethodCache::SlotFor( const BehaviorOte* classPointer, const SymbolOte* selector )
{
	// Object table entries are 8-byte aligned, so the low bits of their
	// addresses are always the same. They are 3 times 8 bytes apart, which still
	// spreads them over all the slots, as 3 and Size have no common factor. Their addresses rather than their Oops,
	// which would take two subtractions.
	const uintptr_t hash = reinterpret_cast<uintptr_t>( selector ) ^ reinterpret_cast<uintptr_t>( classPointer );
	const size_t index = ( hash / alignof( Ote ) ) & ( Size - 1 );
	return &m_entries[ index ];
}

MethodCache::Entry* MethodCache::Add( const BehaviorOte* classPointer, const SymbolOte* selector, MethodOte* method, Primitive::Function primitive )
{
	Entry* entry = SlotFor( classPointer, selector );
	entry->selector = selector;
	entry->classPointer = classPointer;
	entry->method = method;
	entry->primitive = primitive;
	return entry;
}

void MethodCache::Flush()
{
#ifdef _DEBUG
	DumpStats();
#endif

	ZeroMemory( m_entries, sizeof( m_entries ) );
}

#ifdef _DEBUG
void MethodCache::RecordHit()
{
	m_hits++;
}

void MethodCache::RecordMiss()
{
	if( ++m_misses > MaxMisses )
		DumpStats();
}

void MethodCache::DumpStats()
{
	size_t used = 0;
	for( size_t i = 0; i < Size; i++ )
		if( m_entries[ i ].method != NULL )
			used++;

	if( m_hits != 0 || m_misses != 0 ) {
		wchar_t buf[ 256 ];
		_snwprintf_s(
			buf,
			sizeof( buf ) - 1,
			L"%zu method cache hits, %zu misses %.2lf hit ratio, in use %zu, empty %zu\n",
			m_hits,
			m_misses,
			(double) m_hits / ( m_hits + m_misses ? m_hits + m_misses : 1 ),
			used,
			Size - used );
		OutputDebugStringW( buf );
	}

	m_hits = m_misses = 0;
}
#endif
