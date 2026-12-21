#pragma once

/******************************************************************************

	File: OteRef.h

	Description:

	Oops as offsets into the object table: ToOop, FromOop, and OteRef<T>, a
	reference to an object table entry as an object holds it.

	An Oop that isn't a SmallInteger is the offset in bytes of an object table
	entry (an Ote, 32 bytes) from a base address, OopBase. So the table can be
	anywhere in the address space, and the Oops in an image file need no change
	when it is loaded. The base is one entry before the table, so that the first
	entry's Oop is 32, and 0 is no object's. The base is at least 2-byte aligned,
	so the pointer that FromOop makes of a SmallInteger's Oop is odd too, and
	ToOop gives the same Oop back: the VM often makes the pointer before it has
	tested which of the two it has.

	No field of an object holds any other address. A place in a Process's stack is
	its index there (Process::SlotAt), and anything else that a field can't hold
	is kept outside the object.

	Shared by the VM and the compiler, so it depends on nothing of either. The
	functions are in the header, and __forceinline, because they run for almost
	every bytecode: the compiler would otherwise call them in the sources that
	turn automatic inlining off.

******************************************************************************/

#include "SmallIntegers.h"

#include <cassert>
#include <concepts>
#include <cstdint>
#include <type_traits>

// The address that Oops are offsets from. ObjectTable sets it when it allocates
// the table, and it doesn't change after that.
class OopBase
{
public:
	static void Set( uintptr_t address )
	{
		assert( ( address & 1 ) == 0 );
		m_address = address;
	}

	static __forceinline uintptr_t Address()
	{
		return m_address;
	}

private:
	inline static uintptr_t m_address = 0;
};

// Is T the type of an object table entry? The VM says so for TypedOte<T> (Ote.h),
// and the compiler for void, as which it sees the entries (ObjectLayouts.h).
template <class T>
inline constexpr bool IsTableEntry = false;

template <class T>
concept TableEntry = IsTableEntry<std::remove_cv_t<T>>;

// The Oop of an object, from the address of its object table entry
template <TableEntry T>
__forceinline Oop ToOop( T* ote )
{
	const uintptr_t offset = reinterpret_cast<uintptr_t>( ote ) - OopBase::Address();
	// If this fails it's a null pointer, or not the address of an entry
	assert( offset != 0 && offset <= static_cast<Oop>( -1 ) );
	return static_cast<Oop>( offset );
}

// The address of the object table entry of the object with an Oop, as a P (such
// as Ote*): the inverse of ToOop
template <class P>
	requires( std::is_pointer_v<P> && TableEntry<std::remove_pointer_t<P>> )
__forceinline P FromOop( Oop oop )
{
	assert( oop != 0 );
	return reinterpret_cast<P>( OopBase::Address() + oop );
}

// A reference to an object table entry of type T, held in an object or in an
// entry as an Oop. It behaves like a T*: it converts to and from one, and has ->
// and *. It may hold a SmallInteger, if the field can.
template <class T>
class OteRef
{
public:
	OteRef() = default;

	__forceinline OteRef( std::nullptr_t ) : m_oop( 0 )
	{
	}

	__forceinline OteRef( T* ote ) : m_oop( ToOop( ote ) )
	{
	}

	// From a reference to a type that converts to T* (non-const to const)
	template <class U>
		requires std::is_convertible_v<U*, T*>
	__forceinline OteRef( const OteRef<U>& other ) : m_oop( other.AsOop() )
	{
	}

	__forceinline operator T*() const
	{
		return get();
	}

	// An explicit cast to another kind of entry, as for a T*
	template <class U>
		requires( !std::is_same_v<U, T> )
	__forceinline explicit operator U*() const
	{
		return reinterpret_cast<U*>( get() );
	}

	__forceinline explicit operator Oop() const
	{
		return m_oop;
	}

	__forceinline explicit operator bool() const
	{
		return m_oop != 0;
	}

	__forceinline bool operator==( std::nullptr_t ) const
	{
		return m_oop == 0;
	}

	// Only for another OteRef<T>: a T* is compared as a pointer
	template <std::same_as<T> U>
	__forceinline bool operator==( const OteRef<U>& other ) const
	{
		return m_oop == other.AsOop();
	}

	__forceinline T* operator->() const
	{
		return get();
	}

	template <class U = T>
		requires( !std::is_void_v<U> )
	__forceinline U& operator*() const
	{
		return *get();
	}

	// The properties

	__forceinline T* get() const
	{
		return FromOop<T*>( m_oop );
	}

	__forceinline Oop AsOop() const
	{
		return m_oop;
	}

private:
	Oop m_oop;
};

template <class T>
__forceinline Oop ToOop( OteRef<T> ref )
{
	return ref.AsOop();
}
