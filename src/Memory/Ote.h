#pragma once

/******************************************************************************

	File: Ote.h

	Description:

	Definition of object table entry (OTE).

	N.B. The classes here defined are well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "OteTypes.h"
#include "ObjectTable.h"
#include "SmallIntegers.h"
#include "ZeroCountTable.h"

#include <type_traits>
#include <cstdint>

// The null terminator after the characters of a null terminated byte object,
// wide enough for a UTF-16 string
using NullTermType = WCHAR;
constexpr size_t NullTermSize = sizeof( NullTermType );

// So ToOop, FromOop and OteRef take pointers to one
template <class T>
inline constexpr bool IsTableEntry<TypedOte<T>> = true;

// For TypedOte<T>::IdentityHash. ObjectMemory.h can't be included here, as it
// needs this header itself.
class ObjectMemory;

typedef uint8_t count_t;
// An identity hash value: a positive number of HashBits bits (so a SmallInteger),
// assigned when it's first asked for. 0 means that it hasn't been.
typedef uint32_t hash_t;
constexpr int HashBits = 30;

enum class Spaces {
	Normal,
	Virtual,
	Blocks,
	Contexts,
	Dwords,
	Qwords,
	Floats,
	Pools
};
typedef typename std::underlying_type<Spaces>::type space_t;

union OteFlags {
	// Object Creation
	static constexpr space_t NumSpaces = static_cast<space_t>( Spaces::Pools ) + 1;
	// The number of bits that hold the space
	static constexpr int SpaceBits = 3;
	static_assert( NumSpaces <= 1 << SpaceBits );

	struct
	{
		uint8_t free : 1;			 // Is the entry free?
		uint8_t pointer : 1;		 // Pointer bit?
		uint8_t mark : 1;			 // Garbage collector mark
		uint8_t finalize : 1;		 // Should the object be finalized
		uint8_t weakOrZ : 1;		 // weak references if pointers, null term if bytes
		uint8_t space : SpaceBits; // Memory space in which the object resides (used when deallocating)
	};
	uint8_t value;

	// Often it is more efficient to use masking to avoid a 16-bit load operation

	static constexpr uint8_t FreeMask = 1;
	static constexpr uint8_t PointerMask = 1 << 1;
	static constexpr uint8_t MarkMask = 1 << 2;
	static constexpr uint8_t FinalizeMask = 1 << 3;
	static constexpr uint8_t WeakOrZMask = 1 << 4;
	static constexpr uint8_t SpaceMask = 0x7 << 5;

	static constexpr uint8_t WeakMask = ( PointerMask | WeakOrZMask );
};

// An object table entry whose object is a T. Ote is the one for any object.
// This is really opaque to everybody but the ObjectMemory (or should be). The
// bodies stay in the header, as an exception to the rule that they go in the
// .cpp file: this is the VM's hottest code, which must be inlined, and a class
// template used with every kind of object, so moving them would need an
// explicit instantiation in a .cpp file for each type. The image file holds the
// entries as they are, so a change to the data members needs a new type tag for
// the image (IstImageHeader).
template <class T>
class TypedOte
{
public:
	// The largest reference count, which is sticky: it never changes again
	static constexpr count_t maxCount = static_cast<count_t>( -1 );
	static constexpr uint32_t SizeMask = 0x7FFFFFFF;
	static constexpr uint32_t ImmutabilityBit = 0x80000000;
	// The largest body in bytes, which leaves the immutability bit of m_size
	// clear, as a multiple of the size of an Oop. ObjectHeap refuses to allocate
	// more. An index is a SmallInteger, so an object can't have more than
	// MaxSmallInteger elements either, which limits a byte array or a string of
	// bytes to 1 GB.
	static constexpr size_t MaxSize = SizeMask & ~( sizeof( Oop ) - 1 );

	///////////////////////////////////////////////////////////////////////////
	// Reference counting

	__forceinline void CountUp()
	{
#ifdef _DEBUG
		if( m_count < maxCount )
			m_count++;
#else
		// Deliberately truncate to zero to detect sticky
		count_t up = m_count + 1;
		if( up != 0 )
			m_count = up;
#endif
	}

	__forceinline void CountDown()
	{
		assert( m_count > 0 );
		if( m_count != maxCount )
			if( --m_count == 0 )
				ZeroCountTable::Add( (Ote*) this );
	}

	void CountDownStackRef()
	{
		assert( m_count > 0 );
		if( m_count != maxCount )
			if( --m_count == 0 )
				ZeroCountTable::AddStackRef( (Ote*) this );
	}

	// Count down without adding the object to the zero count table. Answers
	// whether the count is now zero.
	__forceinline bool DecRefs()
	{
		return ( m_count != maxCount ) && ( --m_count == 0 );
	}

	__forceinline void BeSticky()
	{
		m_count = maxCount;
	}

	///////////////////////////////////////////////////////////////////////////
	// Size

	__forceinline size_t Size() const
	{
		return m_size & SizeMask;
	}

	__forceinline void SetSize( size_t size )
	{
		assert( size <= SizeMask );
		m_size = static_cast<uint32_t>( size );
	}

	__forceinline size_t WordSize() const
	{
		return Size() / sizeof( Oop );
	}

	__forceinline size_t PointersSize() const
	{
		ASSERT( IsPointers() );
		return Size() / sizeof( Oop );
	}

	// The size, or a negative number if the object is immutable
	__forceinline ptrdiff_t PointersSizeForUpdate() const
	{
		ASSERT( IsPointers() );
		return static_cast<ptrdiff_t>( SignedSize() ) / static_cast<ptrdiff_t>( sizeof( Oop ) );
	}

	__forceinline size_t BytesSize() const
	{
		ASSERT( IsBytes() );
		return Size();
	}

	// The size, or a negative number if the object is immutable
	__forceinline ptrdiff_t BytesSizeForUpdate() const
	{
		ASSERT( IsBytes() );
		return SignedSize();
	}

	// The size of one element of a T: its code unit for a string class, else the
	// type of its m_elements. Only the element counts below use it, so T need
	// only be complete where they are called.
	static constexpr size_t ElementSize()
	{
		if constexpr( requires { typename T::CodeUnit; } )
			return sizeof( typename T::CodeUnit );
		else
			return sizeof( std::remove_extent_t<decltype( T::m_elements )> );
	}

	// The number of elements, or a negative number if the object is immutable
	__forceinline ptrdiff_t SizeForUpdate() const
	{
		return static_cast<ptrdiff_t>( SignedSize() ) / static_cast<ptrdiff_t>( ElementSize() );
	}

	// The number of elements
	__forceinline size_t SizeForRead() const
	{
		return Size() / ElementSize();
	}

	// The size in bytes of the object's body in memory, which for a null terminated
	// object includes its hidden null terminator
	__forceinline size_t SizeWithTerminator() const
	{
		return Size() + ( IsNullTerminated() * NullTermSize );
	}

	// The size with the immutability bit as its sign
	__forceinline int32_t SignedSize() const
	{
		return static_cast<int32_t>( m_size );
	}

	///////////////////////////////////////////////////////////////////////////
	// Immutability (the top bit of the size)

	__forceinline bool IsImmutable() const
	{
		return SignedSize() < 0;
	}

	__forceinline void BeImmutable()
	{
		m_size |= ImmutabilityBit;
	}

	__forceinline void BeMutable()
	{
		m_size &= SizeMask;
	}

	///////////////////////////////////////////////////////////////////////////
	// Flags

	__forceinline BOOL IsFree() const
	{
		return m_flagsWord & OteFlags::FreeMask; /*m_flags.free;*/
	}

	__forceinline void BeFree()
	{
		m_flagsWord |= OteFlags::FreeMask;
	}

	__forceinline void BeAllocated()
	{
		m_flagsWord &= ~OteFlags::FreeMask;
	}

	__forceinline BOOL IsPointers() const
	{
		return m_flags.pointer;
	}

	__forceinline BOOL IsBytes() const
	{
		return !m_flags.pointer;
	}

	__forceinline void BeBytes()
	{
		m_flagsWord &= ~OteFlags::PointerMask;
	}

	__forceinline bool IsWeak() const
	{
		return ( m_flagsWord & OteFlags::WeakMask ) == OteFlags::WeakMask;
	}

	__forceinline bool IsNullTerminated() const
	{
		return ( m_flagsWord & OteFlags::WeakMask ) == OteFlags::WeakOrZMask;
	}

	// Set only the flags
	__forceinline void SetNullTerminated()
	{
		m_flagsWord = ( m_flagsWord & ~OteFlags::PointerMask ) | OteFlags::WeakOrZMask;
	}

	// Set the flags, and take the null terminator off the size
	__forceinline void BeNullTerminated()
	{
		ASSERT( !IsImmutable() );
		SetNullTerminated();
		m_size -= NullTermSize;
	}

	__forceinline BOOL IsFinalizable() const
	{
		return m_flags.finalize;
	}

	__forceinline void BeFinalizable()
	{
		m_flagsWord |= OteFlags::FinalizeMask;
	}

	__forceinline void BeUnfinalizable()
	{
		m_flagsWord &= ~OteFlags::FinalizeMask;
	}

	__forceinline void SetMark( uint8_t mark )
	{
		m_flags.mark = mark;
	}

	__forceinline Spaces HeapSpace() const
	{
		return static_cast<Spaces>( m_flags.space );
	}

	///////////////////////////////////////////////////////////////////////////
	// Class and identity

	__forceinline bool IsBehavior() const
	{
		return IsMetaclass() || m_oteClass->IsMetaclass();
	}

	// Defined in VmPointers.h, after Pointers
	bool IsMetaclass() const;

	// Defined in VmPointers.h, after Pointers
	bool IsNil() const;

	__forceinline size_t Index() const
	{
		return this - reinterpret_cast<const TypedOte<T>*>( ObjectTable::Begin() );
	}

	__forceinline hash_t IdentityHash()
	{
		// This needs to be a loop in case NextIdentityHash ever returns zero
		while( m_idHash == 0 )
			m_idHash = ObjectMemory::NextIdentityHash();
		return m_idHash;
	}

	///////////////////////////////////////////////////////////////////////////
	// Data

	T* m_location;					// Pointer to array of elements which is the object
	OteRef<BehaviorOte> m_oteClass; // Class Oop
	// Size is now in the OTE too, if zero then m_location should be NULL
	uint32_t m_size; // In practice max size is maximum positive SmallInteger, i.e. 16r3FFFFFFF, around 1GB

	union {
		struct
		{
			union {
				OteFlags m_flags; // 8-bits of flags
				uint8_t m_ubFlags;
			};
			count_t m_count;
			uint16_t m_unused;
		};
		uint32_t m_flagsWord;
	};
	hash_t m_idHash; // 0 until the identity hash is first asked for
};

#include "StObject.h"

// NilOutPointer is defined in VmPointers.h, after Pointers
