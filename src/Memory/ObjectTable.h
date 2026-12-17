#pragma once

// ObjectTable.h: the object table (ObjectTable.cpp), an array with an entry (OTE)
// for each object. An object pointer (Oop) is the offset of its entry in the
// table (OteRef.h). The entry points to the object's body (mostly in the
// ObjectHeap) and holds its class, size, flags and reference count. The free
// entries are in a list. The address space for the whole table is reserved at
// the start, and its memory is committed as the table grows. A static class.

#include "OteTypes.h"

class ObjectTable
{
public:
	// The table starts with the permanent objects, in an order fixed by the
	// image: the registry (0), nil (1), true (2), false (3), the empty String
	// (4), the delimiter String (5), the empty Array (6) and the 256 Characters,
	// which the VM finds by index
	static constexpr size_t FirstBuiltInIdx = 1;
	static constexpr size_t FirstCharacterIdx = 7;
	static constexpr size_t NumCharacters = 256;
	static constexpr size_t NumPermanent = FirstCharacterIdx + NumCharacters;

	// The limits of the maximum size that an image can be saved with: at least
	// this many entries more than the table has, and at most MaxSizeLimit. That
	// is as many as Oops can refer to, since they are offsets in 32 bits: about
	// 178.9 million, a multiple of 64 K entries because Allocate rounds up to
	// that.
	static constexpr size_t MinHeadroom = 16384;
	static constexpr size_t MaxSizeLimit = 2730 * 64 * 1024;

	// Allocate the table, with at least size entries, which can grow to at least
	// maxSize. All but the permanent objects' entries are on the free list.
	// Answers false if that fails, after telling the user why.
	static bool Allocate( size_t maxSize, size_t size );
	// Free the table's memory. The objects' bodies must be freed before.
	static void Release();

	// Take an entry off the free list, for a new object. The caller must fill it
	// in. If there are none left this causes an access violation, on which the
	// exception filter calls GrowAt.
	static Ote* TakeEntry();
	// Put the entry of an object with a count of zero back on the free list
	static void FreeEntry( Ote* ote );

	// For loading the table: leave the first usedSize entries off the free list,
	// and add one of them that is free
	static void InitializeFreeList( size_t usedSize );
	static void AddFree( Ote* ote );

	// After an access violation: if the address is that of the entry after the
	// last one, make the table larger, and answer true
	static bool GrowAt( uintptr_t address );
	// After a compaction, when only the first usedSize entries are in use: free
	// the memory at the end of the table, and put the other entries on the free
	// list
	static void Shrink( size_t usedSize );

	// Count the entries on the free list
	static size_t CountFree();

	static Ote* At( size_t index );
	// The first entry, and the end of the last one
	static Ote* Begin();
	static Ote* End();
	// The number of entries, used and free, and the number it can grow to
	static size_t Size();
	static size_t MaxSize();

	static bool IsPermanent( const Ote* ote );
#ifdef _DEBUG
	// Is it the address of an entry?
	static bool Includes( const Ote* ote );
	// Is the free list as long as it should be?
	static bool IsFreeListValid();
#endif

private:
	// The memory added each time the table grows, which must be a multiple of
	// the page size and of the size of an entry. The table always has a multiple
	// of GrowthEntries, so that it ends at the end of a page.
	static constexpr size_t GrowthBytes = 0x30000;
	static constexpr size_t GrowthEntries = 8192;

	// A free entry's link to the next one, which is stored in its m_location
	static Ote* NextFree( const Ote* ote );
	static void SetNextFree( Ote* ote, const Ote* next );
	// Make each entry from first up to end free and link it to the one after it
	static void LinkFree( Ote* first, const Ote* end );

	static Ote* m_entries;
	static size_t m_size;
	static size_t m_maxSize;
	// The list doesn't end with a null, but with End(): using that entry causes
	// an access violation, on which the table grows
	static Ote* m_freeList;
#ifdef _DEBUG
	static size_t m_freeCount;
#endif
};
