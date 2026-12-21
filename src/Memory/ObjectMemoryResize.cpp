/******************************************************************************

	File: ObjectMemoryResize.cpp

	Description:

	Resizing objects (members of class ObjectMemory)

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "Interpreter.h"
#include "ObjectHeap.h"
#include "MemoryChecker.h"

// Smalltalk classes
#include "StBehavior.h" // Need to look at class flags, and fixed fields
#include "StVirtualObject.h"
#include "StByteArray.h"
#include "ObjectPrinter.h"

using namespace St;

///////////////////////////////////////////////////////////////////////////////
// Use with care. Neither initialises new space, or cleans up old pointers
// which are sized away!!  Although this is a public function, since sometimes
// we don't need the ref. count adjustment and initialisation performed by the
// safer high-level resize() functions. Use of the latter is, however, encouraged.

#pragma auto_inline( off )

template <size_t Extra>
POBJECT ObjectMemory::BasicResize( Ote* ote, size_t byteSize )
{
	ASSERT( !IsIntegerObject( ote ) );
	POBJECT pObject;

	/*	#ifdef _DEBUG
			Trace()<< L"Resizing ";
			Interpreter::printObject(Oop(ote), Trace());
			Trace()<< L" (" << ote->m_location<< L") from size " << ObjectMemory::SizeWithTerminator(ote)<< L" to size " << byteSize<< L"\n";
		#endif
	*/
	switch( ote->HeapSpace() ) {
	case Spaces::Normal: {
		//			TRACE("Resizing normal object...\n");
		pObject = ote->m_location;
		pObject = ObjectHeap::ReallocateLarge( pObject, byteSize + Extra );

		if( pObject ) {
			ote->m_location = pObject;
			ote->SetSize( byteSize );
		}
		break;
	}

	case Spaces::Virtual:
		//			TRACE("Resizing virtual object...\n");
		pObject = ResizeVirtual( ote, byteSize + Extra );
		break;

	case Spaces::Pools: {
#ifdef _DEBUG
		if( abs( ExecutionTrace::Level() ) > 0 )
			MemoryChecker::CheckPools();
#endif

		// May be able to do some quicker resizing here if size is still in same pool?
		if( ( byteSize + Extra ) <= ObjectHeap::MaxSmallSize ) {
			pObject = ObjectHeap::AllocateSmall( byteSize + Extra );
		} else {
			pObject = ObjectHeap::AllocateLarge( byteSize + Extra );
			ote->m_flags.space = static_cast<space_t>( Spaces::Normal );
		}

		POBJECT pOldObject = ote->m_location;
		auto oldSize = ote->Size();
		memcpy( pObject, pOldObject, min( oldSize, byteSize ) );
		ObjectHeap::FreeSmall( pOldObject, ote->SizeWithTerminator() );
		ote->m_location = pObject;
		ote->SetSize( byteSize );
		break;
	}

	default:
		// Not resizeable
		return nullptr;
	}

#ifdef _DEBUG
	if( abs( ExecutionTrace::Level() ) > 0 )
		MemoryChecker::CheckPools();
	//		Trace()<< L"After Resize: ";
	//		Interpreter::printObject(Oop(ote), Trace());
	//		Trace()<< L"\n";
#endif

	return pObject;
}

// Resize an object in VirtualSpace (commit/decommit some memory)
// N.B. Assumes that there are no ref. counted object above shrinkTo (primarily intended for
// Process stacks)
POBJECT ObjectMemory::ResizeVirtual( Ote* ote, size_t newByteSize )
{
	ASSERT( ote->HeapSpace() == Spaces::Virtual );

	VariantObject* pObject = static_cast<VariantObject*>( ote->m_location );
	VirtualObject* pVObj = reinterpret_cast<VirtualObject*>( pObject );
	VirtualObjectHeader* pBase = pVObj->Header();
	size_t maxByteSize = pBase->MaxAllocation();
	maxByteSize;
	size_t currentTotalByteSize = pBase->CurrentAllocation();
	ASSERT( RoundUp( currentTotalByteSize, PageSize ) == currentTotalByteSize );
	auto newTotalByteSize = RoundUp( newByteSize + sizeof( VirtualObjectHeader ), PageSize );
	// Minimum virtual allocation is one page (4k normally)
	ASSERT( newTotalByteSize >= PageSize );

	if( newTotalByteSize > currentTotalByteSize ) {
		// The object is increasing in size - commit some more memory
		ASSERT( newByteSize <= maxByteSize );
		size_t allocSize = newTotalByteSize - currentTotalByteSize;
		ASSERT( RoundUp( allocSize, PageSize ) == allocSize );
		if( !::VirtualAlloc( reinterpret_cast<uint8_t*>( pBase ) + currentTotalByteSize, allocSize, MEM_COMMIT, PAGE_READWRITE ) )
			return 0; // Request to resize failed
	} else if( newTotalByteSize < currentTotalByteSize ) {
		const Behavior* behavior = ote->m_oteClass->m_location;
		behavior;
		// The object is shrinking - decommit some memory
		ASSERT( newByteSize > ( ObjectHeaderSize + behavior->FixedFields() ) * sizeof( Oop ) );

		auto pCeiling = reinterpret_cast<Oop*>( reinterpret_cast<uint8_t*>( pBase ) + newTotalByteSize );

		// Determine the size of the committed region above shrinkTo
		MEMORY_BASIC_INFORMATION mbi;
		VERIFY( ::VirtualQuery( pCeiling, &mbi, sizeof( mbi ) ) == sizeof( mbi ) );
		ASSERT( mbi.AllocationBase == pBase );
		if( mbi.State == MEM_COMMIT ) {
			// Decommit memory above new ceiling
			VERIFY( ::VirtualFree( pCeiling, mbi.RegionSize, MEM_DECOMMIT ) );
		}
	}

	// And resize the object as far as Smalltalk is concerned to the nearest page boundary
	// above and including shrinkTo
	// pBase->SetCurrentAllocation(newTotalByteSize);
	ote->SetSize( newByteSize );

	return pObject;
}

#pragma auto_inline( on )

///////////////////////////////////////////////////////////////////////////////
// Safe public resizing functions.

VariantByteObject* ObjectMemory::Resize( BytesOte* ote, size_t newByteSize )
{
	ASSERT( !IsIntegerObject( ote ) && ote->IsBytes() );

	auto totalByteSize = newByteSize + SizeOfPointers( 0 ); // Add header size

	auto pByteObj = ote->m_location;
	auto oldByteSize = ote->Size();

	if( ote->IsNullTerminated() ) {
		pByteObj = reinterpret_cast<VariantByteObject*>( ObjectMemory::BasicResize<NullTermSize>( reinterpret_cast<Ote*>( ote ), totalByteSize ) );
		ASSERT( pByteObj != nullptr ); // Null-terminated objects should always be resizeable
		__assume( pByteObj != nullptr );

		// Ensure we have a null-terminator
		*reinterpret_cast<NullTermType*>( &pByteObj->m_fields[ totalByteSize ] ) = 0;
	} else
		pByteObj = reinterpret_cast<VariantByteObject*>( ObjectMemory::BasicResize<0>( reinterpret_cast<Ote*>( ote ), totalByteSize ) );

	if( pByteObj && totalByteSize > oldByteSize ) {
		// The object grew, so ensure it is properly initialized
		memset( reinterpret_cast<uint8_t*>( pByteObj ) + oldByteSize, 0, totalByteSize - oldByteSize );
	}

	return pByteObj;
}

VariantObject* ObjectMemory::Resize( PointersOte* ote, size_t newPointers, bool bRefCount )
{
	ASSERT( !IsIntegerObject( ote ) && ote->IsPointers() );

	VariantObject* pObj = ote->m_location;
	const auto oldPointers = ote->PointersSize();

	// If resizing the active process, then we don't do any ref. counting as refs from
	// the current stack are not counted (we used deferred ref. counting)
	if( bRefCount )
		for( auto i = newPointers; i < oldPointers; i++ )
			CountDown( pObj->m_fields[ i ] );

	// Reallocate the object to the new size (bigger or smaller)
	pObj = reinterpret_cast<VariantObject*>( BasicResize<0>( reinterpret_cast<Ote*>( ote ), SizeOfElements( newPointers, sizeof( Oop ) ) ) );

	if( pObj ) {
		ASSERT( newPointers == ote->PointersSize() );
		newPointers = ote->PointersSize();

		// Initialize any new pointers to Nil (indices must fit in a SmallInteger)
		const Oop nil = Oop( Pointers.Nil );
		for( auto i = oldPointers; i < newPointers; i++ )
			pObj->m_fields[ i ] = nil;
	}

	return pObj;
}

// POBJECT ObjectMemory::resize(Ote* ote, MWORD newSize)
//{
//	ASSERT(!ote->IsImmutable());
//
//	POBJECT pNewBody;
//	if (ote->IsPointers())
//	{
//		// Add fixed fields of class, so newSize is now VM word length excluding header
//		// Some objects may size with a granularity greater than one pointer, so we
//		// must ask the object what size it would like to be for the new requested size.
//		// This is all down by the sizeOfObjectFor() method
//
//		bool bCountDownRemoved = reinterpret_cast<Ote*>(Interpreter::ActualActiveProcessPointer()) != ote;
//		pNewBody = resize(reinterpret_cast<PointersOte*>(ote),
//							sizeOfObjectFor(ote, newSize),
//							bCountDownRemoved);
//	}
//	else
//	{
//		pNewBody = resize(reinterpret_cast<BytesOte*>(ote), newSize);
//	}
//
//	return pNewBody;
// }
