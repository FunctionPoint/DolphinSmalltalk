#pragma once

/******************************************************************************

	File: ObjectMemory.h

	Description:

	Object Memory management class declarations for Dolphin Smalltalk
	(see the "Blue Book" specification)

******************************************************************************/

#include "Ist.h"
#include "StObject.h"
#include "StVirtualObject.h"
#include "StBehavior.h"
#include "StMemoryManager.h"

#include <bit>
#include <concepts>
#include <type_traits>

// We don't want inline expansion of recursive functions thankyou
// #pragma inline_depth(32)
// #pragma inline_recursion(off)

enum class ByteElementSize : size_t {
	Bytes = 0,
	Words = 1,
	Quads = 2
};

///////////////////////////////////////////////////////////////////////////////
// Class of Object Memory Managers

class ObjectMemory
{
public:
	// Public interface for use of Interpreter
	static bool Initialize();
	static void InitializeMemoryManager();
	static void Terminate();

	// Object Pointer access
	static void StorePointerWithValue( Oop& oopSlot, Oop oopValue );
	static void StorePointerWithValue( Ote*& oteSlot, Ote* oteValue );
	static void StorePointerWithValue( Oop& oopSlot, Ote* oteValue );
	// Into an object's field, which holds the entry's Oop (not an Ote*&, which is
	// an address)
	template <class T>
	static void StorePointerWithValue( OteRef<T>& slot, T* value )
	{
		static_assert( sizeof( slot ) == sizeof( Oop ) );
		StorePointerWithValue( reinterpret_cast<Oop&>( slot ), reinterpret_cast<Ote*>( value ) );
	}
	static void NilOutPointer( Ote*& ote );

	// Use these versions to store values which are not themselves ref. counted
	static void StorePointerWithUnrefCntdValue( Oop&, Oop );

	// Formerly Private reference count management
	static void CountUp( Oop objectPointer );
	static void CountDown( Oop rootObjectPointer );
	// Free an object with a count of zero, and those that only it refers to
	// (used by the ZeroCountTable)
	static void FreeUnreferenced( Ote* rootOte );
	static void DeallocateByteObject( Ote* );
	// Free one object, whatever refers to it or it refers to. NOT the normal way
	// to clean up an object (normally done by counting down)
	static void Deallocate( Ote* ote );

	// Class pointer access
	static BehaviorOte* FetchClassOf( Oop objectPointer );

	static ByteElementSize GetBytesElementSize( BytesOte* ote );

	static VirtualOte* NewVirtualObject( BehaviorOte* classPointer, size_t initialSize, size_t maxSize );
	static PointersOte* NewPointerObject( BehaviorOte* classPointer );
	static PointersOte* NewPointerObject( BehaviorOte* classPointer, size_t instanceSize );
	static PointersOte* NewUninitializedPointerObject( BehaviorOte* classPointer, size_t instanceSize );
	template <bool MaybeZ, bool Initialize>
	static BytesOte* NewByteObject( BehaviorOte* classPointer, size_t instanceByteSize );
	template <class T>
	static TypedOte<T>* NewUninitializedNullTermObject( size_t instanceByteSize );
	static BytesOte* NewByteObject( BehaviorOte* classPointer, size_t instanceByteSize, const void* pBytes );
	static Ote* CopyElements( Ote* oteObj, size_t startingAt, size_t countfrom );

	// Resizing objects (RAW - assumes no. ref counting to be done)
	template <size_t extra>
	static POBJECT BasicResize( Ote* ote, size_t byteSize /*should include header*/ );
	static POBJECT ResizeVirtual( Ote* ote, size_t byteSize /*ditto*/ );

	// More useful (and safe) entry points from Interpreter
	static St::VariantObject* Resize( PointersOte* objectPointer, size_t newPointers, bool bRefCount );
	static St::VariantByteObject* Resize( BytesOte* objectPointer, size_t newBytes );

	static BytesOte* ShallowCopy( BytesOte* ote );
	static PointersOte* ShallowCopy( PointersOte* ote );

	// Pointer Swapping
	static void OneWayBecome( Ote* firstPointer, Ote* secondPointer );

	// GC support
	static size_t OopsUsed();

	// Test Oop of objects class
	static bool IsPointers( Oop objectPointer ); // faster than Interpreter::IsPointers()
	static bool IsBytes( Oop objectPointer );

	// All these routines fail for SmallIntegers (hence the OTE argument)
	static bool IsMetaclass( const Ote* ote );
	static bool IsBehavior( Oop objectPointer );
	static bool IsContext( const Ote* ote );

	static bool InheritsFrom( const BehaviorOte* behaviorPointer, const BehaviorOte* classPointer );
	static bool IsKindOf( Oop objectPointer, const BehaviorOte* classPointer );

	// Answer whether the object with Oop objectPointer is an instance or subinstance
	// of the Behavior object with Oop classPointer;
	template <typename T>
	static bool IsKindOf( const TypedOte<T>* ote, const BehaviorOte* classPointer )
	{
		ASSERT( !IsIntegerObject( ote ) );
		const BehaviorOte* behaviorPointer = ote->m_oteClass;
		return InheritsFrom( behaviorPointer, classPointer );
	}

	// More C++ like interface

	// Sadly, this is not legal, since operator[] cannot be static
	// static POBJECT operator[](Oop objectPointer);
	static uint8_t* ByteAddressOfObject( Oop& objectPointer );		   // pointer to header (or SmallInteger)
	static uint8_t* ByteAddressOfObjectContents( Oop& objectPointer ); // pointer to body (or SmallInteger)

	// The mark that the garbage collector gives an object it can reach changes
	// with each collection. Objects always have the current mark between
	// collections.
	static void MarkObject( Ote* ote );
	// Change the current mark. Answers flags with the old one.
	static OteFlags NextMark();

	static void Finalize( Ote* ote );

	// Make the counts of the objects in the VM registry (_Pointers) overflow, so
	// that the VM needn't count its references to them
	static void AddVmRefs();

#ifdef _DEBUG
	static bool IsValidOop( Oop );
#endif

	// The flags of a new object in the space, with the current GC mark
	static OteFlags FlagsFor( Spaces space );

	// Does an object have the current GC mark?
	template <class T>
	static bool HasCurrentMark( TypedOte<T>* const ote )
	{
		return ote->m_flags.mark == m_spaceOteBits[ static_cast<space_t>( Spaces::Normal ) ].mark;
	}

#ifdef _DEBUG
	static void DumpStats();
	static void CheckPoint();
#endif

	static St::MemoryManager* GetMemoryManager();

	static constexpr size_t MinimumVirtualMemoryAvailable = 256 * 1024 * 1024;

	static hash_t NextIdentityHash();
	// The state of the generator of identity hashes, which the image keeps
	static uint32_t IdentityHashSeed();
	static void SetIdentityHashSeed( uint32_t seed );

private:
	// Free one object with a count of zero (or queue it for finalization), as
	// part of FreeUnreferenced
	static void FreeOne( Ote* ote );
	// Take an object table entry for a new object
	static Ote* AllocateOop( POBJECT pLocation );
	static POBJECT AllocObject( size_t objectSize, Ote*& ote );
	static POBJECT AllocLargeObject( size_t objectSize, Ote*& ote );
	// The size in bytes of a number of elements. If that is more than an object
	// can hold, raise the exception that an allocation of it would. Without this
	// the product could overflow, and look like a small size.
	static size_t SizeOfElements( size_t count, size_t elementSize );

	// Check the constants PageSize and AllocationGranularity against those of
	// Windows. Answers false if they differ, after telling the user.
	static bool CheckPageSize();

public: // Public Data
	// The Windows virtual memory page size and allocation granularity, which the VM assumes (as the CRT does) so that
	// rounding to them is cheap. The VM refuses to start if they differ (CheckPageSize).
	static constexpr size_t PageSize = 0x1000;			   // 4 KB
	static constexpr size_t AllocationGranularity = 0x10000; // 64 KB
	static constexpr size_t OopsPerPage = PageSize / sizeof( Oop );

	// n rounded up to a multiple of pow2, which must be a power of 2. pow2 is
	// converted to n's type.
	template <std::integral T>
	static constexpr T RoundUp( T n, std::type_identity_t<T> pow2 )
	{
		assert( std::has_single_bit( static_cast<std::make_unsigned_t<T>>( pow2 ) ) );
		return ( n + pow2 - 1 ) & ~( pow2 - 1 );
	}

private: // Private Data
	static uint32_t m_nNextIdHash; // Next identity hash value to use

	static OteFlags m_spaceOteBits[ OteFlags::NumSpaces ];
};
