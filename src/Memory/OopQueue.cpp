/******************************************************************************

	File: OopQueue.cpp

	Description:

	The members of the class template OopQueue (OopQueue.h), and its instances.

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "GarbageCollector.h"
#include "OopQueue.h"

// Smalltalk classes
#include "StArray.h"
#include "StProcess.h"

using namespace St;

template <typename T>
void OopQueue<T>::UseBuffer( ArrayOte* bufferArray, size_t nGrowthGranularity, bool bShrink )
{
	m_bufferArray = bufferArray;
	m_nGrowthGranularity = nGrowthGranularity;
	ASSERT( ObjectMemory::FetchClassOf( ToOop( bufferArray ) ) == Pointers.ClassArray );
	Array& array = *m_bufferArray->m_location;
	m_nSize = bufferArray->PointersSize();
	ASSERT( m_nSize >= 2 );
	m_pBuffer = reinterpret_cast<Slot*>( array.m_elements );

	// Now find the head and tail

	// Skip tail (head always points at an empty slot)
	const T nil = Nil();
	while( m_pBuffer[ m_nHead ] != nil )
		m_nHead = ( m_nHead + 1 ) % m_nSize;

	while( m_nHead < m_nSize && m_pBuffer[ m_nHead ] == nil )
		m_nHead++;

	if( m_nHead == m_nSize ) {
		// Its empty
		m_nHead = m_nTail = 0;
		if( bShrink ) {
			m_nSize = m_nGrowthGranularity;
			m_pBuffer = reinterpret_cast<Slot*>( ObjectMemory::Resize(
												  reinterpret_cast<PointersOte*>( m_bufferArray ), m_nSize, false )
												  ->m_fields );
		}
	} else {
		size_t next = m_nHead--;
		ASSERT( m_pBuffer[ next ] != nil );
		do {
			m_nTail = next;
			next = ( next + 1 ) % m_nSize;
		} while( m_pBuffer[ next ] != nil );
		ASSERT( m_pBuffer[ m_nTail ] != nil );
	}
	ASSERT( m_pBuffer[ m_nHead ] == nil );
}

template <typename T>
void OopQueue<T>::Push( T objectPointer )
{
	ASSERT( m_pBuffer != nullptr );
	__assume( m_pBuffer != nullptr );

	if( ++m_nTail == m_nSize ) // Conditional check much quicker than division required for remainder
		m_nTail = 0;
	if( m_nTail == m_nHead )
		Overflow();
	// Take a reference to the object when appending to queue
	ObjectMemory::CountUp( AsOop( objectPointer ) );
	m_pBuffer[ m_nTail ] = objectPointer;
}

template <typename T>
T OopQueue<T>::Pop()
{
	if( IsEmpty() )
		return Underflow();
	m_nHead = ( m_nHead + 1 ) % m_nSize;
	T objectPointer = m_pBuffer[ m_nHead ];
	m_pBuffer[ m_nHead ] = Nil();
	return objectPointer;
}

template <typename T>
size_t OopQueue<T>::Count()
{
	// Remember the slot pointed at by m_hHead is empty
	return m_nTail < m_nHead ? m_nSize - m_nHead + m_nTail : m_nTail - m_nHead;
}

template <typename T>
bool OopQueue<T>::IsFull() const
{
	ASSERT( m_pBuffer );
	return m_nHead == ( m_nTail + 1 ) % m_nSize;
}

template <typename T>
bool OopQueue<T>::IsEmpty() const
{
	ASSERT( m_pBuffer );
	return m_nHead == m_nTail;
}

template <typename T>
void OopQueue<T>::OnCompact()
{
	GarbageCollector::UpdateOop( m_bufferArray );
}

template <typename T>
void OopQueue<T>::Overflow()
{
	size_t oldSize = m_nSize;
	m_nSize += m_nGrowthGranularity;
	m_pBuffer = reinterpret_cast<Slot*>( ObjectMemory::Resize( reinterpret_cast<PointersOte*>( m_bufferArray ), m_nSize, false )->m_fields );
	if( m_nTail == 0 )
		// We don't want the tail to wrap around to 0, as we've now increased the size
		m_nTail = oldSize;
	else {
		// The queue is split i.e. it has wrapped around, so we need to
		// move those elements between the front and the old size so that they
		// end at old size (this is quite likely to be an overlapping move).
		const size_t numToMove = oldSize - m_nHead;
		const T nil = Nil();
		for( size_t i = 1; i <= numToMove; i++ ) {
			m_pBuffer[ m_nSize - i ] = m_pBuffer[ oldSize - i ];
			m_pBuffer[ oldSize - i ] = nil;
		}
		m_nHead = m_nSize - numToMove;

		// The newly calculated tail value will be correct
	}
}

template <typename T>
T OopQueue<T>::Underflow()
{
	return Nil();
}

template <typename T>
Oop OopQueue<T>::AsOop( T value )
{
	if constexpr( std::is_pointer_v<T> )
		return ToOop( value );
	else
		return value;
}

template <typename T>
T OopQueue<T>::Nil()
{
	if constexpr( std::is_pointer_v<T> )
		return reinterpret_cast<T>( Pointers.Nil.get() );
	else
		return ToOop( Pointers.Nil );
}

// Every type of element in use needs a line here
template class OopQueue<Oop>;
template class OopQueue<Ote*>;
template class OopQueue<SemaphoreOte*>;
