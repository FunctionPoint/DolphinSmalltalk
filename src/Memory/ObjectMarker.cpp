/******************************************************************************

	File: ObjectMarker.cpp

	Description:

	The marking of objects for the garbage collector (class ObjectMarker,
	ObjectMarker.h)

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMarker.h"
#include "Interpreter.h"

// Smalltalk classes
#include "StBehavior.h"

#include <algorithm>
#include <thread>

namespace {
// The initial capacity of the first thread's stack, and the capacity above which
// it is released after a collection (in Oops)
constexpr size_t InitialStackCapacity = 64 * 1024;
constexpr size_t MaxRetainedStackCapacity = 1024 * 1024;

// A thread with fewer objects on its stack keeps them to itself
constexpr size_t MinSharedSize = 1024;

// More threads than this would be waiting for the same memory
constexpr unsigned MaxThreads = 8;

// An object's flags, which another thread may be changing. Only the mark changes
// while marking. If two threads find an object unmarked, both visit it, which
// does no harm, and is cheaper than preventing it.
uint8_t ReadFlags( Ote* ote )
{
	return std::atomic_ref<uint8_t>( ote->m_ubFlags ).load( std::memory_order_relaxed );
}

void WriteFlags( Ote* ote, uint8_t flags )
{
	std::atomic_ref<uint8_t>( ote->m_ubFlags ).store( flags, std::memory_order_relaxed );
}
}

///////////////////////////////////////////////////////////////////////////////
// Marking

void ObjectMarker::Start( uint8_t weaknessMask )
{
	assert( m_stack.empty() );
	m_weaknessMask = weaknessMask;
	m_currentMark = ObjectMemory::FlagsFor( Spaces::Normal ).value & OteFlags::MarkMask;
	m_stack.reserve( InitialStackCapacity );
}

void ObjectMarker::Add( Ote* ote )
{
	Add( ote, m_stack );
}

void ObjectMarker::AddAlways( Ote* ote )
{
	ObjectMemory::MarkObject( ote );
	m_stack.push_back( ToOop( ote ) );
}

void ObjectMarker::Add( Ote* ote, Stack& stack )
{
	const uint8_t flags = ReadFlags( ote );
	if( ( flags & OteFlags::MarkMask ) != m_currentMark ) {
		WriteFlags( ote, flags ^ OteFlags::MarkMask );
		stack.push_back( ToOop( ote ) );
	}
}

void ObjectMarker::Mark()
{
	m_threadCount = 1;
	Work( m_stack );
}

void ObjectMarker::MarkInParallel()
{
	m_threadCount = std::clamp( Interpreter::NumberOfProcessors(), 1u, MaxThreads );
	m_waiting = 0;
	m_wanted = 0;
	m_finished = false;

	// Threads of their own, not tasks of the concurrency runtime, as they wait
	// for each other: marking ends only when all of them have run out of work
	std::vector<std::jthread> threads;
	for( size_t i = 1; i < m_threadCount; i++ )
		threads.emplace_back( [ this ]() {
			Stack stack;
			if( TakeWork( stack ) )
				Work( stack );
		} );
	Work( m_stack );
	// The destructors wait for the threads to end
}

void ObjectMarker::Work( Stack& stack )
{
	// Depth first, with a stack rather than by recursion, so that a long chain of
	// references can't overflow the C stack
	do {
		while( !stack.empty() ) {
			Ote* const ote = FromOop<Ote*>( stack.back() );
			stack.pop_back();

			// The class is always visited, as it is held in the entry
			Add( reinterpret_cast<Ote*>( ote->m_oteClass.get() ), stack );

			const size_t count = StrongPointerCount( ote );
			const Oop* const fields = reinterpret_cast<const Oop*>( ote->m_location );
			for( size_t i = 0; i < count; i++ )
				if( !IsIntegerObject( fields[ i ] ) )
					Add( FromOop<Ote*>( fields[ i ] ), stack );

			if( m_wanted.load( std::memory_order_relaxed ) != 0 && stack.size() >= MinSharedSize )
				ShareWork( stack );
		}
	} while( TakeWork( stack ) );
}

size_t ObjectMarker::StrongPointerCount( const Ote* ote ) const
{
	const uint8_t flags = ReadFlags( const_cast<Ote*>( ote ) );
	if( !( flags & OteFlags::PointerMask ) )
		return 0;
	return flags & m_weaknessMask
			   ? ote->m_oteClass->m_location->m_instanceSpec.fixedFields
			   : ote->WordSize();
}

void ObjectMarker::Finish()
{
	assert( m_stack.empty() );
	if( m_stack.capacity() > MaxRetainedStackCapacity )
		Stack().swap( m_stack );
}

///////////////////////////////////////////////////////////////////////////////
// Sharing the work between threads

void ObjectMarker::ShareWork( Stack& stack )
{
	const auto middle = stack.begin() + stack.size() / 2;
	Stack half( middle, stack.end() );
	stack.erase( middle, stack.end() );
	{
		std::lock_guard lock( m_mutex );
		m_shared.push_back( std::move( half ) );
		UpdateWanted();
	}
	m_workShared.notify_one();
}

bool ObjectMarker::TakeWork( Stack& stack )
{
	if( m_threadCount == 1 )
		return false;

	std::unique_lock lock( m_mutex );
	m_waiting++;
	if( m_shared.empty() ) {
		if( m_waiting == m_threadCount ) {
			// No thread has any work left that could lead to more
			m_finished = true;
			m_wanted = 0;
			m_workShared.notify_all();
			return false;
		}
		UpdateWanted();
		m_workShared.wait( lock, [ this ]() { return m_finished || !m_shared.empty(); } );
		if( m_finished )
			return false;
	}
	m_waiting--;
	stack = std::move( m_shared.back() );
	m_shared.pop_back();
	UpdateWanted();
	return true;
}

void ObjectMarker::UpdateWanted()
{
	m_wanted = m_waiting > m_shared.size() ? m_waiting - m_shared.size() : 0;
}
