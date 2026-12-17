#pragma once

/******************************************************************************

	File: OopQueue.h

	Description:

	Ring Buffer for Oops. The members are defined in OopQueue.cpp, which
	instantiates the template for each type of element in use.

******************************************************************************/

#include "Ote.h"

#include <type_traits>

template <typename T>
class OopQueue
{
public:
	// Use the Array as the queue's buffer. It may already hold elements.
	void UseBuffer( ArrayOte* bufferArray, size_t nGrowthGranularity, bool bShrink );

	// Append an object, counting the reference to it. The queue grows if full.
	void Push( T objectPointer );

	// Remove the first object and answer it, or nil if the queue is empty.
	// Answered Oop has artificially raised ref. count
	T Pop();

	void OnCompact();

	// The number of elements in the queue
	size_t Count();
	bool IsFull() const;
	bool IsEmpty() const;

private:
	// An element as the buffer (an Array) holds it: an Oop, or a reference to an
	// object table entry
	using Slot = std::conditional_t<std::is_pointer_v<T>, OteRef<std::remove_pointer_t<T>>, T>;

	// The queue overflowed, grow it to accomodate more elements
	void Overflow();
	T Underflow();

	static Oop AsOop( T value );
	static T Nil();

	ArrayOte* m_bufferArray = nullptr; // Object pointer of buffer (an Array)
	Slot* m_pBuffer = nullptr;		   // Pointer to the elements of the above
	size_t m_nHead = 0;				   // Head of queue, from where items popped: Index of free slot before first item in queue
	size_t m_nTail = 0;				   // Tail of queue, to where items pushed: Index of last item in queue
	size_t m_nSize = 0;				   // Current queue size
	size_t m_nGrowthGranularity = 0;   // The number of pointers by which to grow on overflow
};
