/******************************************************************************

	File: GarbageCollector.cpp

	Description:

	The garbage collector (class GarbageCollector, GarbageCollector.h)

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "GarbageCollector.h"
#include "ConstantSpace.h"
#include "FinalizationQueues.h"
#include "Interpreter.h"
#include "MemoryChecker.h"
#include "ObjectHeap.h"
#include "ObjectPrinter.h"
#include "ObjectTable.h"
#include "OtePools.h"
#include "VirtualMachine.h"

// Smalltalk classes
#include "StBehavior.h" // We need to check class flags such as indexability, etc,

using namespace St;

uint8_t GarbageCollector::m_weaknessMask = OteFlags::WeakOrZMask;
ObjectMarker GarbageCollector::m_marker;

namespace {
// A table with at least this many entries is marked on several threads. The
// booted image has more.
constexpr size_t MinParallelMarkSize = 100000;

// The number of table entries in a batch that one thread goes through
constexpr size_t BatchSize = 64 * 1024;

size_t BatchCount( size_t first, size_t end )
{
	return ( end - first + BatchSize - 1 ) / BatchSize;
}

// Call f( batch, begin, end ) for each batch of the table entries from index
// first up to end, on several threads
template <class F>
void ForEachBatch( size_t first, size_t end, F f )
{
	concurrency::parallel_for( size_t( 0 ), BatchCount( first, end ), [ = ]( size_t batch ) {
		const size_t start = first + batch * BatchSize;
		f( batch, ObjectTable::At( start ), ObjectTable::At( min( start + BatchSize, end ) ) );
	} );
}
}

void GarbageCollector::Collect( uintptr_t flags, Oop* const sp )
{
	ZeroCountTable::Empty( sp );
	ReclaimInaccessibleObjects( flags );
	ZeroCountTable::Populate( sp );

	VirtualMachine::Current().Finalization().ScheduleFinalization();
}

///////////////////////////////////////////////////////////////////////////////
// Marking

void GarbageCollector::MarkRoot( Ote* ote )
{
	m_marker.Add( ote );
}

void GarbageCollector::MarkAccessibleFrom( Ote* ote )
{
	m_marker.AddAlways( ote );
	m_marker.Mark();
}

///////////////////////////////////////////////////////////////////////////////
// Reclaiming

void GarbageCollector::ReclaimInaccessibleObjects( uintptr_t flags )
{
	m_weaknessMask = static_cast<uint8_t>( flags & NoWeakness ? 0 : OteFlags::WeakOrZMask );

	// The object that replaces lost weak references
	const Oop corpse = _Pointers.Corpse;
	assert( !IsIntegerObject( corpse ) );

	if( corpse == Oop( _Pointers.Nil ) ) {
		tracelock lock( Trace() );
		Trace() << L"GC: WARNING, attempted GC before Corpse registered." << std::endl;
		return; // Refuse to garbage collect if the corpse is invalid
	}

#ifdef _DEBUG
	MemoryChecker::CheckReferences();
#endif

	// Move to the "next" GC mark (really a toggle). We'll need the old mark to rescue objects
	OteFlags oldMark = ObjectMemory::NextMark();

	// Starting from the roots of the world, visit all objects which are still reachable
	// along a chain of strong references. We may later need to 'rescue' some unmarked objects
	// reachable from dying objects which are queued for finalization. Should these rescued objects
	// also be finalizable, then this will delay their finalization until their parent has disappeared.
	m_marker.Start( m_weaknessMask );
	MarkRoot( ObjectTable::At( 0 ) );
	Interpreter::MarkRoots();
	if( ObjectTable::Size() >= MinParallelMarkSize )
		m_marker.MarkInParallel();
	else
		m_marker.Mark();

	// Every object reachable from the roots of the world will now have the current mark bit,
	// any objects with the old mark bit can be discarded.

	// Now locate all the unmarked objects, and the weak ones, in table order
	struct Found {
		std::vector<Ote*> unmarked;
		std::vector<Ote*> weak;
	};
	const uint8_t curMark = ObjectMemory::FlagsFor( Spaces::Normal ).value;
	const bool findWeak = m_weaknessMask != 0;
	std::vector<Found> batches( BatchCount( ObjectTable::NumPermanent, ObjectTable::Size() ) );
	ForEachBatch( ObjectTable::NumPermanent, ObjectTable::Size(), [ &batches, curMark, findWeak ]( size_t batch, Ote* begin, const Ote* end ) {
		Found& found = batches[ batch ];
		for( Ote* ote = begin; ote < end; ote++ ) {
			const uint8_t oteFlags = ote->m_ubFlags;
			if( oteFlags & OteFlags::FreeMask )
				continue;
			if( ( oteFlags ^ curMark ) & OteFlags::MarkMask ) // Not accessible from roots of world?
				found.unmarked.push_back( ote );
			if( findWeak && ( oteFlags & OteFlags::WeakMask ) == OteFlags::WeakMask )
				found.weak.push_back( ote );
		}
	} );

	// Rescue the unmarked objects that are finalizable, by visiting all objects accessible from them. An
	// object that was marked by rescuing another one is accessible from that one, so it isn't finalized yet.
	for( const Found& found : batches ) {
		for( Ote* ote : found.unmarked ) {
			const uint8_t oteFlags = ote->m_ubFlags;
			if( ( oteFlags & OteFlags::FinalizeMask ) && ( ( oteFlags ^ curMark ) & OteFlags::MarkMask ) ) {
				MarkAccessibleFrom( ote );
				// We must ensure that if a finalizable object is circularly referenced, directly
				// or indirectly, that we don't prevent it ever being finalized.
				ote->SetMark( oldMark.mark );
			}
		}
	}

	// Nil out weak references. This has to wait until all finalizable objects have been visited, so that we
	// don't end up nilling out weak references to objects that are accessible from them.
	size_t queuedForBereavement = 0;
	for( const Found& found : batches ) {
		for( Ote* ote : found.weak ) {
			const uint8_t oteFlags = ote->m_ubFlags;
			// Does the weak object either have the current mark or is it finalizable? If so its losses are
			// replaced with references to the corpse object, and it may be sent a loss notification
			if( ( ( oteFlags ^ curMark ) & ( OteFlags::MarkMask | OteFlags::FinalizeMask ) ) != OteFlags::MarkMask ) {
				SmallInteger losses = 0;
				PointersOte* otePointers = reinterpret_cast<PointersOte*>( ote );
				const size_t size = otePointers->PointersSize();
				VariantObject* weakObj = otePointers->m_location;
				const Behavior* weakObjClass = ote->m_oteClass->m_location;
				const auto fixedFields = weakObjClass->FixedFields();
				for( size_t j = fixedFields; j < size; j++ ) {
					Oop fieldPointer = weakObj->m_fields[ j ];
					if( !IsIntegerObject( fieldPointer ) ) {
						Ote* fieldOte = FromOop<Ote*>( fieldPointer );
						const uint8_t fieldFlags = fieldOte->m_ubFlags;
						if( fieldFlags & OteFlags::FreeMask ) {
							weakObj->m_fields[ j ] = corpse;
							losses++;
						} else if( ( fieldFlags ^ curMark ) & OteFlags::MarkMask ) {
							assert( !ObjectMemory::HasCurrentMark( fieldOte ) );
							// We must correctly maintain ref. count of dying object,
							// just in case it is in (or will be in) the finalization queue
							fieldOte->DecRefs();
							weakObj->m_fields[ j ] = corpse;
							losses++;
						}
					}
				}

				// If any bereavements were suffered, then inform the weak object
				if( losses && weakObjClass->IsMourner() ) {
					queuedForBereavement++;
					VirtualMachine::Current().Finalization().QueueForBereavement( ote, IntegerObjectOf( losses ) );
#ifdef _DEBUG
					{
						tracelock lock( Trace() );
						Trace() << L"Weakling: " << ote << L" (" << std::hex << reinterpret_cast<uintptr_t>( ote ) << L") lost " << std::dec << losses << L" elements" << std::endl;
					}
#endif
					// We must also ensure that it and its referenced objects are marked since we're
					// rescuing it.
					MarkAccessibleFrom( ote );
				}
			}
		}
	}

	// Marking is finished
	m_marker.Finish();

#ifdef _DEBUG
	{
		// Ensure the permanent objects have the current mark too
		const Ote* pEndPerm = ObjectTable::At( ObjectTable::NumPermanent );
		for( Ote* ote = ObjectTable::Begin(); ote < pEndPerm; ote++ )
			ObjectMemory::MarkObject( ote );
	}
#endif

	// Now sweep through the unmarked objects, and finalize/deallocate any objects which are STILL
	// unmarked
	size_t deletions = 0;
	size_t queuedForFinalize = 0;
	for( const Found& found : batches ) {
		for( Ote* ote : found.unmarked ) {
			const uint8_t oteFlags = ote->m_ubFlags;
			assert( !( oteFlags & OteFlags::FreeMask ) );
			if( ( oteFlags ^ curMark ) & OteFlags::MarkMask ) // Still unmarked?
			{
				// Object still unmarked, so either deallocate it OR queue it for finalization
				assert( !ObjectMemory::HasCurrentMark( ote ) );

				// We found a dying object, finalize it if necessary
				if( !( oteFlags & OteFlags::FinalizeMask ) ) {
					// It doesn't want finalizing, so we can free it
					// Countdown all refs from objects which are to be
					// deallocated - but not recursively, since marking
					// has already identified ALL objects which need to
					// be freed - thus maintaining correct reference counts
					// on objects which survive the garbage collect

					// First we remove the reference to the class
					BehaviorOte* classPointer = ote->m_oteClass;

					if( classPointer->IsFree() ) {
#ifdef _DEBUG
						{
							tracelock lock( Trace() );
							Trace()
								<< L"GC WARNING: " << LPVOID( ote ) << L'/' << ote->Index()
								<< L" (size " << ote->Size() << L") has freed class "
								<< LPVOID( classPointer ) << L'/' << classPointer->Index() << std::endl;
						}
#endif
					} else {
						classPointer->DecRefs();
					}

					// If not a pointer object, then nothing further to do
					if( ote->IsPointers() ) {
						PointersOte* otePointers = reinterpret_cast<PointersOte*>( ote );
						const size_t lastPointer = otePointers->PointersSize();
						VariantObject* varObj = otePointers->m_location;
						for( auto f = 0u; f < lastPointer; f++ ) {
							Oop fieldPointer = varObj->m_fields[ f ];
							if( !IsIntegerObject( fieldPointer ) ) {
								Ote* fieldOte = FromOop<Ote*>( fieldPointer );
								// Could have been previously deleted during GC
								if( !fieldOte->IsFree() )
									fieldOte->DecRefs();
							}
						}
					}

					// We must ensure count really zero as some deallocation routines may not do this
					// (normally objects are only deallocated when the count hits zero)
					ote->m_count = 0;
					ObjectMemory::Deallocate( ote );
					deletions++;
				} else {
					VirtualMachine::Current().Finalization().QueueForFinalization( ote );
					// Prevent a second finalization
					ote->BeUnfinalizable();
					// We must ensure the object has the current mark so that it doesn't cock up the
					// next GC in case it survives that long
					ObjectMemory::MarkObject( ote );
					queuedForFinalize++;
				}
			}
		}
	}

	ObjectHeap::CompactSmallBlocks();

#ifdef _DEBUG
	MemoryChecker::CheckReferences();
#endif

#ifdef _DEBUG
	if( deletions > 0 ) {
		tracelock lock( Trace() );
		Trace()
			<< L"GC: Completed, " << deletions << L" objects reclaimed, "
			<< queuedForFinalize << L" queued for finalization, "
			<< queuedForBereavement << L" weak lose elements" << std::endl;
	}
#endif
}

///////////////////////////////////////////////////////////////////////////////
// Compacting

size_t GarbageCollector::Compact( Oop* const sp )
{
	TRACE( L"Compacting OT, size %d, ...\n", ObjectTable::Size() );
	ZeroCountTable::Empty( sp );

	// First perform a normal GC
	ReclaimInaccessibleObjects( Normal );

	OtePools::Clear();

	Ote* const firstFree = MoveEntries();

	// Now we can update the objects using the forwarding pointers in the old slots

	// The registry's pointers are updated too
	ConstantSpace::MakeWritable();

	const size_t used = firstFree - ObjectTable::Begin();
	ForEachBatch( 0, used, []( size_t, Ote* begin, const Ote* end ) {
		for( Ote* ote = begin; ote < end; ote++ )
			UpdateObject( ote );
	} );

	ConstantSpace::MakeReadOnly();

	// We must inform the interpreter that it needs to update any cached Oops from the forward pointers
	// before we rebuild the free list (which will destroy those pointers to the new OTEs)
	Interpreter::OnCompact();

	ObjectTable::Shrink( used );

	// Could do this before or after check refs, since that can account for Zct state
	ZeroCountTable::Populate( sp );

#ifdef _DEBUG
	Interpreter::CheckReferences();
#endif

	ObjectHeap::Compact();

	TRACE( L"... OT compacted, size %d, used %d.\n", ObjectTable::Size(), used );

	VirtualMachine::Current().Finalization().ScheduleFinalization();

	return used;
}

Ote* GarbageCollector::MoveEntries()
{
	// Walk the OT from the bottom to locate free entries, and from the top to locate candidates to move
	size_t moved = 0;
	Ote* last = ObjectTable::End() - 1;
	Ote* first = ObjectTable::Begin();
	while( true ) {
		// Look for a tail ender
		while( last > first && last->IsFree() )
			last--;
		// Look for a free slot
		while( first < last && !first->IsFree() )
			first++;
		if( first == last )
			break; // Met in the middle, we're done

		assert( first->IsFree() );
		assert( !last->IsFree() );

		// Copy the tail ender over the free slot
		*first = *last;
		moved++;
		// Leave forwarding pointer in the old slot
		last->m_location = reinterpret_cast<POBJECT>( first );
		last->BeFree();
		last->m_count = 0;
		// Advance last as we've moved this slot
		last--;
	}

	assert( last == first );
	// At this point, last == first, and the first free slot will be that after last

	TRACE( L"%d OTEs compacted\n", moved );

	return last + 1;
}

void GarbageCollector::UpdateObject( Ote* ote )
{
	assert( !ote->IsFree() );

	UpdateOop( ote->m_oteClass );

	if( ote->IsPointers() ) {
		VariantObject* varObj = static_cast<VariantObject*>( ote->m_location );
		const size_t lastPointer = ote->PointersSize();
		for( size_t i = 0; i < lastPointer; i++ ) {
			// This will get nicely optimised by the Compiler
			Oop fieldPointer = varObj->m_fields[ i ];

			// We don't need to visit SmallIntegers and objects we've already visited
			if( !IsIntegerObject( fieldPointer ) ) {
				Ote* fieldOte = FromOop<Ote*>( fieldPointer );
				// If pointing at a free'd object ,then it has been moved
				if( fieldOte->IsFree() ) {
					Oop movedTo = ToOop( reinterpret_cast<Ote*>( fieldOte->m_location ) );
					assert( ObjectMemory::IsValidOop( movedTo ) && !FromOop<Ote*>( movedTo )->IsFree() );
					// Get the new OTE from the old ...
					varObj->m_fields[ i ] = movedTo;
				}
			}
		}
		// TODO: Uncommit any virtual memory that is not currently in use by a virtual object (i.e. shrink process stacks)
	}
	// else, we don't even need to look at the body of byte objects any more
}
