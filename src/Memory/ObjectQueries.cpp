/******************************************************************************

	File: ObjectQueries.cpp

	Description:

	Searches through all the objects (class ObjectQueries, ObjectQueries.h)

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectQueries.h"
#include "ObjectTable.h"
#include "Interpreter.h"

// Smalltalk classes
#include "StArray.h"
#include "StInteger.h"

using namespace St;

typedef std::vector<Ote*> OteVector;
typedef std::pair<OteVector*, size_t> Batch;

// Answer an Array of the objects for which pred is true. The object table is
// scanned in parallel: on a machine with 12 logical cores that is about twice as
// fast for the simplest scan (InstancesOf), which is probably limited by the
// memory bandwidth, two to five times for SubinstancesOf, the most when there
// are few matches, and four times for ReferencesTo. To measure this, use
// #primAllInstances and #primAllSubinstances, as #allInstances and
// #allSubinstances collect garbage first.
template <typename Predicate>
static ArrayOte* SelectObjects( const Predicate& pred )
{
	ZeroCountTable::Reconcile();

	concurrency::combinable<OteVector> selected;

	// Parallel scan of the object table
	Ote* const pOt = ObjectTable::Begin();
	const size_t tableSize = ObjectTable::Size();
	const size_t chunkSize = tableSize / Interpreter::NumberOfProcessors();
	const auto selectIfMatching = [ & ]( Ote& ote ) {
		if( !ote.IsFree() && pred( &ote ) )
			selected.local().emplace_back( &ote );
	};
	concurrency::parallel_for_each( pOt, pOt + tableSize, selectIfMatching, concurrency::simple_partitioner( max( chunkSize, 16384 ) ) );

	// Assemble batch results
	size_t total = 0;
	std::vector<Batch> batches;
	batches.reserve( Interpreter::NumberOfProcessors() );
	selected.combine_each( [ & ]( OteVector& v ) {
		batches.emplace_back( Batch( &v, total ) );
		total += v.size();
	} );

	ArrayOte* arrayPointer = Array::NewUninitialized( total );
	Array* array = arrayPointer->m_location;

	constexpr size_t minParallelBatch = 8192;

	// If there are only a few results, it is not worth parallelizing the merge (although it is never of huge benefit anyway)
	if( total < minParallelBatch * 2 ) {
		auto pElem = array->m_elements;
		selected.combine_each( [ & ]( OteVector& v ) {
			for( auto it = v.cbegin(); it != v.cend(); ++it, ++pElem ) {
				auto ote = *it;
				*pElem = ToOop( ote );
				ote->CountUp();
			}
		} );
	} else {
		size_t range = total / Interpreter::NumberOfProcessors();
		concurrency::parallel_for_each( batches.cbegin(), batches.cend(), [ & ]( const Batch& batch ) {
			auto results = batch.first;
			auto pElem = &(array->m_elements[batch.second]);
			for (auto it = batch.first->cbegin(); it != batch.first->cend(); ++it, ++pElem)
			{
				auto ote = *it;
				*pElem = ToOop(ote);
				ote->CountUp();
			} }, concurrency::simple_partitioner( max( range, minParallelBatch ) ) );
	}

	return arrayPointer;
}

ArrayOte* ObjectQueries::InstancesOf( const BehaviorOte* classPointer )
{
	return SelectObjects( [ & ]( const Ote* ote ) { return ote->m_oteClass == classPointer; } );
}

ArrayOte* ObjectQueries::SubinstancesOf( const BehaviorOte* classPointer )
{
	return SelectObjects( [ & ]( const Ote* ote ) { return ObjectMemory::InheritsFrom( ote->m_oteClass, classPointer ); } );
}

// Answer the number of fields to search for references. The indexed fields of a
// weak object are weak references.
static size_t ReferenceCount( const Ote* ote, bool includeWeakRefs )
{
	if( !ote->IsPointers() )
		return 0;
	return ote->IsWeak() && !includeWeakRefs
			   ? ote->m_oteClass->m_location->m_instanceSpec.fixedFields
			   : ote->PointersSize();
}

ArrayOte* ObjectQueries::ReferencesTo( Oop object, bool includeWeakRefs )
{
	return SelectObjects( [ & ]( const Ote* ote ) {
		if( ToOop( ote->m_oteClass ) == object )
			return true;

		const VariantObject* body = static_cast<const VariantObject*>( ote->m_location );
		const size_t count = ReferenceCount( ote, includeWeakRefs );
		for( size_t i = 0; i < count; i++ )
			if( body->m_fields[ i ] == object )
				return true;
		return false;
	} );
}

///////////////////////////////////////////////////////////////////////////////
// Counting instances

struct InstStats {
	size_t count = 0;
	size_t bytes = 0;
};

// Hashes a class by its index in the object table
class ClassIndexHash
{
public:
	size_t operator()( const BehaviorOte* ote ) const
	{
		return ote->Index();
	}
};

typedef std::unordered_map<BehaviorOte*, InstStats, ClassIndexHash> ClassCountMap;

static size_t StorageSize( Ote* ote )
{
	size_t bodySize = ote->SizeWithTerminator();
	// The body is rounded to a multiple of 8 bytes
	return ObjectMemory::RoundUp( bodySize, 8 ) + sizeof( Ote );
}

// Store the three elements for a class in the answer: the class, the number of
// its instances and the bytes they use, which can be a LargeInteger
static void StoreStats( Array* classStats, size_t index, Oop oopClass, const InstStats& stats )
{
	ObjectMemory::CountUp( oopClass );
	classStats->m_elements[ index ] = oopClass;
	classStats->m_elements[ index + 1 ] = IntegerObjectOf( stats.count );
	Oop bytesUsed = Integer::NewUIntPtr( stats.bytes );
	ObjectMemory::CountUp( bytesUsed );
	classStats->m_elements[ index + 2 ] = bytesUsed;
}

ArrayOte* ObjectQueries::InstanceCounts( ArrayOte* oteClasses )
{
	ClassCountMap counts;

	const Ote* pEnd = ObjectTable::End();
	InstStats* stats = nullptr;
	const BehaviorOte* oteLastClass = nullptr;
	for( Ote* ote = ObjectTable::Begin(); ote < pEnd; ote++ ) {
		if( !ote->IsFree() ) {
			BehaviorOte* oteClass = ote->m_oteClass;
			if( oteClass != oteLastClass ) {
				stats = &counts[ oteClass ];
				oteLastClass = oteClass;
			}
			stats->count++;
			stats->bytes += StorageSize( ote );
		}
	}

	if( oteClasses->IsNil() ) {
		ArrayOte* oteClassStats = Array::New( counts.size() * 3 );
		size_t i = 0;
		for( const auto& [ oteClass, classStats ] : counts ) {
			StoreStats( oteClassStats->m_location, i, ToOop( oteClass ), classStats );
			i += 3;
		}
		return oteClassStats;
	}

	const size_t count = oteClasses->PointersSize();
	ArrayOte* oteClassStats = Array::New( count * 3 );
	for( size_t i = 0; i < count; i++ ) {
		const Oop oopClass = oteClasses->m_location->m_elements[ i ];
		InstStats classStats;
		if( ObjectMemory::IsBehavior( oopClass ) ) {
			const auto it = counts.find( FromOop<BehaviorOte*>( oopClass ) );
			if( it != counts.end() )
				classStats = it->second;
		}
		StoreStats( oteClassStats->m_location, i * 3, oopClass, classStats );
	}
	return oteClassStats;
}
