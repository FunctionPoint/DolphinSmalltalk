// OtePools.cpp: the pools of free objects that the VM recycles (OtePools.h)

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "OtePools.h"

// Smalltalk classes
#include "StContext.h"
#include "StBlockClosure.h"
#include "StExternal.h"

using namespace St;

OtePool OtePools::m_qwords;
OtePool OtePools::m_floats;
OtePool OtePools::m_contexts;
OtePool OtePools::m_blocks;

OtePool& OtePools::Qwords()
{
	return m_qwords;
}

OtePool& OtePools::Floats()
{
	return m_floats;
}

OtePool& OtePools::Contexts()
{
	return m_contexts;
}

OtePool& OtePools::Blocks()
{
	return m_blocks;
}

// Not inlined, because it would make StackResult's functions too big to be
// inlined into the bytecode loop, which slows down SmallInteger arithmetic
__declspec( noinline ) BytesOte* OtePools::NewUint64( uint64_t value, BehaviorOte* classPointer )
{
	BytesOte* ote = m_qwords.NewByteObject( classPointer, sizeof( uint64_t ), Spaces::Qwords );
	ASSERT( ObjectMemory::HasCurrentMark( ote ) );

	// The class can differ, as the pool is used for all kinds of 8-byte objects
	ote->m_oteClass = classPointer;
	*reinterpret_cast<uint64_t*>( ote->m_location->m_fields ) = value;

	return ote;
}

void OtePools::Clear()
{
	// Pooled Contexts and BlockClosures may have been shrunk to their user's
	// size, so give them back their full size first, or they would be freed
	// into a pool of smaller chunks
	m_contexts.ResizeObjects( SizeOfPointers( Context::FixedSize + Context::MaxEnvironmentTemps ) );
	m_blocks.ResizeObjects( SizeOfPointers( BlockClosure::FixedSize + BlockClosure::MaxCopiedValues ) );

	m_qwords.Clear();
	m_floats.Clear();
	m_contexts.Clear();
	m_blocks.Clear();
}

size_t OtePools::FreeCount()
{
	return m_qwords.FreeCount() + m_floats.FreeCount() + m_contexts.FreeCount() + m_blocks.FreeCount();
}

#ifdef _DEBUG
void OtePools::DumpStats()
{
	m_qwords.DumpStats();
	m_floats.DumpStats();
	m_contexts.DumpStats();
	m_blocks.DumpStats();
}
#endif
