#pragma once

// ZeroCountTable.h: the Zero Count Table, or ZCT (ZeroCountTable.cpp), which
// holds the objects that are new or whose reference count has dropped to zero.
// References from the active process's stack aren't counted, so such an object
// may still be in use there. When the table is full it is reconciled: the
// objects in it that the stack doesn't refer to are freed. A static class.

#include "OteTypes.h"

class ZeroCountTable
{
public:
	// Reserve the table's memory. Answers false if that fails, after telling
	// the user why.
	static bool Initialize();

	// Add an object with a reference count of zero. This may reconcile the
	// table, so if the object is in use the stack must already refer to it.
	// With DEBUG_CHECK_MEMORY (pch.h) it always does, to find errors early.
	static void Add( Ote* ote );
	// The same for an object or a SmallInteger, which is ignored
	static void AddOop( Oop oop );
	// Add an object found on the stack while the table is being populated,
	// growing the table if it is full
	static void AddStackRef( Ote* ote );

	// Free the objects that aren't in use, and populate the table again.
	// Answers the active process's stack pointer.
	static Oop* Reconcile();
	// The two halves of Reconcile, for work that needs the true reference
	// counts, and for switching processes. Empty counts the references from the
	// active process's stack, up to sp, and frees the objects in the table that
	// still have a count of zero; Populate takes those references off again,
	// adding the objects whose count drops to zero.
	static void Empty( Oop* const sp );
	static void Populate( Oop* const sp );

#ifdef _DEBUG
	static void Dump();
#endif

	// True between Empty and Populate
	static bool IsReconciling();
#ifdef _DEBUG
	static bool Includes( Ote* ote );
#endif

private:
	static constexpr uint32_t MinSize = 2048;			// Initial size. Benchmarking shows this to be the best size at present.
	static constexpr uint32_t ReserveSize = 512 * 1024; // Allow up to 0.5 million objects to be ref'd only from stack of active process

	static void Grow();
	static void Shrink();

	static Ote** m_entries;
	static ptrdiff_t m_entryCount; // The number of entries, or -1 while reconciling
	static ptrdiff_t m_highWater;  // The number of entries at which the table is reconciled
	static bool m_isReconciling;

#ifdef _DEBUG
	static size_t m_deletedCount; // The objects freed by the last Empty
	static DWORD m_lastReconcileTicks;
#endif
};
