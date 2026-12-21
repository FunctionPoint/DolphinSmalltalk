/******************************************************************************

	File: ObjectMemoryAllocation.cpp

	Description:

	Creating and copying objects (members of class ObjectMemory)

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "ObjectHeap.h"
#include "ObjectTable.h"
#include "MemoryChecker.h"
#include "Interpreter.h"
#include "ObjectPrinter.h"

// Smalltalk classes
#include "StVirtualObject.h"
#include "StByteArray.h"
#include "StString.h"

#include <algorithm>

using namespace St;

///////////////////////////////////////////////////////////////////////////////
// Keep these above the pragma below, which would stop the compiler inlining
// them into their callers

// Take an object table entry for a new object. This runs for almost every object
// created.
Ote* ObjectMemory::AllocateOop( POBJECT pLocation )
{
	// N.B. By not ref. counting class here, we make a useful saving of a redundant
	// ref. counting operation in primitiveNew and primitiveNewWithArg

	Ote* ote = ObjectTable::TakeEntry();

	// Set OTE fields of the Oop
	ote->m_location = pLocation;

	// Maintain the last used garbage collector mark to speed up collections
	// Doing this will also reset the free bit and set the pointer bit
	// so byte allocations will need to reset it
	ote->m_flagsWord = *reinterpret_cast<uint8_t*>( &m_spaceOteBits[ static_cast<space_t>( Spaces::Pools ) ] );
	ote->m_idHash = 0;

	return ote;
}

BytesOte* ObjectMemory::NewByteObject( BehaviorOte* classPointer, size_t cBytes, const void* pBytes )
{
	ASSERT( (Ote*) classPointer != Pointers.Nil );
	ASSERT( !classPointer->m_location->m_instanceSpec.nullTerminated );
	BytesOte* oteBytes = NewByteObject<false, false>( classPointer, cBytes );
	memcpy( oteBytes->m_location->m_fields, pBytes, cBytes );
	return oteBytes;
}

size_t ObjectMemory::SizeOfElements( size_t count, size_t elementSize )
{
	if( count > Ote::MaxSize / elementSize ) [[unlikely]]
		ObjectHeap::RaiseNoMemory( count > SIZE_MAX / elementSize ? SIZE_MAX : count * elementSize );
	return count * elementSize;
}

// No auto-inlining of the functions below please
#pragma auto_inline( off )

///////////////////////////////////////////////////////////////////////////////
// Public object allocation routines

// Rarely used, so don't inline it
POBJECT ObjectMemory::AllocLargeObject( size_t objectSize, Ote*& ote )
{
	POBJECT pObj = static_cast<POBJECT>( ObjectHeap::AllocateLarge( RoundUp( objectSize, sizeof( Oop ) ) ) );

	// AllocateOop expects crit section to be used
	ote = AllocateOop( pObj );
	ote->SetSize( objectSize );
	ote->m_flags.space = static_cast<space_t>( Spaces::Normal );
	return pObj;
}

inline POBJECT ObjectMemory::AllocObject( size_t objectSize, Ote*& ote )
{
	// Callers are expected to round requests to Oop granularity
	if( objectSize <= ObjectHeap::MaxSmallSize ) {
		// Smallblock heap already has space for object size at start of obj which includes
		// heap overhead,etc, and is rounded to a paragraph size
		// Why not alloc. four bytes less, overwrite this size with our object size, and then
		// move back the object body pointer by four. On delete need to reapply the object
		// size back into the object? - No wouldn't work because of the way heap accesses
		// adjoining objects when freeing!

		POBJECT pObj = static_cast<POBJECT>( ObjectHeap::AllocateSmall( objectSize ) );
		ote = AllocateOop( pObj );
		ote->SetSize( objectSize );
		ASSERT( ote->HeapSpace() == Spaces::Pools );
		return pObj;
	} else {
		return AllocLargeObject( objectSize, ote );
	}
}

///////////////////////////////////////////////////////////////////////////////
// Object copying (mostly allocation)

PointersOte* ObjectMemory::ShallowCopy( PointersOte* ote )
{
	ASSERT( !ote->IsBytes() );

	// A pointer object is a bit more tricky to copy (but not much)
	VariantObject* obj = ote->m_location;
	BehaviorOte* classPointer = ote->m_oteClass;

	PointersOte* copyPointer;
	size_t size;

	if( ote->HeapSpace() != Spaces::Virtual ) {
		size = ote->PointersSize();
		copyPointer = NewPointerObject( classPointer, size );
	} else {
		Interpreter::ResizeActiveProcess();

		size = ote->PointersSize();

		VirtualObject* pVObj = reinterpret_cast<VirtualObject*>( obj );
		VirtualObjectHeader* pBase = pVObj->Header();
		size_t maxByteSize = pBase->MaxAllocation();
		size_t currentTotalByteSize = pBase->CurrentAllocation();

		VirtualOte* virtualCopy = ObjectMemory::NewVirtualObject(
			classPointer,
			currentTotalByteSize / sizeof( Oop ),
			maxByteSize / sizeof( Oop ) );
		if( virtualCopy ) {
			pVObj = virtualCopy->m_location;
			pBase = pVObj->Header();
			ASSERT( pBase->MaxAllocation() == maxByteSize );
			ASSERT( pBase->CurrentAllocation() == currentTotalByteSize );
			virtualCopy->SetSize( ote->Size() );

			copyPointer = reinterpret_cast<PointersOte*>( virtualCopy );
		} else {
			return nullptr;
		}
	}

	// Now copy over all the fields
	VariantObject* copy = copyPointer->m_location;
	ASSERT( copyPointer->PointersSize() == size );
	for( auto i = 0u; i < size; i++ ) {
		copy->m_fields[ i ] = obj->m_fields[ i ];
		CountUp( obj->m_fields[ i ] );
	}
	return copyPointer;
}

///////////////////////////////////////////////////////////////////////////////
// Public object Instantiation (see also ObjectMemory.h)
//
// These methods return Oops rather than Ote*'s because we want the type to be
// opaque to external users, and to be interchangeable with uinptr_ts.
//

PointersOte* ObjectMemory::NewPointerObject( BehaviorOte* classPointer )
{
	ASSERT( IsBehavior( ToOop( classPointer ) ) );
	return NewPointerObject( classPointer, classPointer->m_location->FixedFields() );
}

PointersOte* ObjectMemory::NewPointerObject( BehaviorOte* classPointer, size_t oops )
{
	PointersOte* ote = NewUninitializedPointerObject( classPointer, oops );

	// Initialise the fields to nils
	const Oop nil = Oop( Pointers.Nil ); // Loop invariant (otherwise compiler reloads each time)
	VariantObject* pLocation = ote->m_location;
	const size_t loopEnd = oops;
	for( size_t i = 0; i < loopEnd; i++ )
		pLocation->m_fields[ i ] = nil;

	ASSERT( ote->IsPointers() );

	return reinterpret_cast<PointersOte*>( ote );
}

PointersOte* ObjectMemory::NewUninitializedPointerObject( BehaviorOte* classPointer, size_t oops )
{
	const size_t objectSize = SizeOfElements( oops, sizeof( Oop ) );
	Ote* ote;
	AllocObject( objectSize, ote );
	ASSERT( ( objectSize > ObjectHeap::MaxPooledSize && ote->HeapSpace() == Spaces::Normal ) || ote->HeapSpace() == Spaces::Pools );

	// These are stored in the object itself
	ASSERT( ote->Size() == objectSize );
	classPointer->CountUp();
	ote->m_oteClass = classPointer;

	// DO NOT Initialise the fields to nils

	ASSERT( ote->IsPointers() );

	return reinterpret_cast<PointersOte*>( ote );
}

template <bool MaybeZ, bool Initialized>
BytesOte* ObjectMemory::NewByteObject( BehaviorOte* classPointer, size_t elementCount )
{
	Behavior& byteClass = *classPointer->m_location;
	Ote* ote;

	if( !MaybeZ || !byteClass.m_instanceSpec.nullTerminated ) {
		ASSERT( !classPointer->m_location->m_instanceSpec.nullTerminated );

		VariantByteObject* newBytes = static_cast<VariantByteObject*>( AllocObject( elementCount + SizeOfPointers( 0 ), ote ) );
		ASSERT( ( elementCount > ObjectHeap::MaxPooledSize && ote->HeapSpace() == Spaces::Normal ) || ote->HeapSpace() == Spaces::Pools );

		ASSERT( ote->Size() == elementCount + SizeOfPointers( 0 ) );

		if( Initialized ) {
			// Byte objects are initialized to zeros (but not the header)
			// Note that we round up to initialize to the next machine word
			ZeroMemory( newBytes->m_fields, RoundUp( elementCount, sizeof( Oop ) ) );
			classPointer->CountUp();
		}

		ote->m_oteClass = classPointer;
		ote->BeBytes();
	} else {
		ASSERT( classPointer->m_location->m_instanceSpec.nullTerminated );

		size_t objectSize;

		switch( reinterpret_cast<const StringClass&>( byteClass ).Encoding() ) {
		case StringEncoding::Ansi:
		case StringEncoding::Utf8:
			objectSize = elementCount * sizeof( AnsiString::CodeUnit );
			break;
		case StringEncoding::Utf16:
			objectSize = SizeOfElements( elementCount, sizeof( Utf16String::CodeUnit ) );
			break;
		case StringEncoding::Utf32:
			objectSize = SizeOfElements( elementCount, sizeof( Utf32String::CodeUnit ) );
			break;
		default:
			__assume( false );
			break;
		}

		// TODO: Allocate the correct number of null term bytes based on the encoding
		objectSize += NullTermSize;

		VariantByteObject* newBytes = static_cast<VariantByteObject*>( AllocObject( objectSize + SizeOfPointers( 0 ), ote ) );
		ASSERT( ( objectSize > ObjectHeap::MaxPooledSize && ote->HeapSpace() == Spaces::Normal ) || ote->HeapSpace() == Spaces::Pools );

		ASSERT( ote->Size() == objectSize + SizeOfPointers( 0 ) );

		if( Initialized ) {
			// Byte objects are initialized to zeros (but not the header)
			// Note that we round up to initialize to the next machine word
			ZeroMemory( newBytes->m_fields, RoundUp( objectSize, sizeof( Oop ) ) );
			classPointer->CountUp();
		} else {
			// We still want to ensure the null terminator is set, even if not initializing the rest of the object
			*reinterpret_cast<NullTermType*>( &newBytes->m_fields[ objectSize - NullTermSize ] ) = 0;
		}

		ote->m_oteClass = classPointer;
		ote->BeNullTerminated();
		assert( ote->IsBytes() );
	}

	return reinterpret_cast<BytesOte*>( ote );
}

// Explicit instantiations
template BytesOte* ObjectMemory::NewByteObject<false, false>( BehaviorOte*, size_t );
template BytesOte* ObjectMemory::NewByteObject<false, true>( BehaviorOte*, size_t );
template BytesOte* ObjectMemory::NewByteObject<true, false>( BehaviorOte*, size_t );
template BytesOte* ObjectMemory::NewByteObject<true, true>( BehaviorOte*, size_t );

template <class T>
TypedOte<T>* ObjectMemory::NewUninitializedNullTermObject( size_t byteSize )
{
	Ote* ote;
	AllocObject( byteSize + NullTermSize + SizeOfPointers( 0 ), ote );
	ote->m_oteClass = FromOop<BehaviorOte*>( Pointers.pointers[ T::PointersIndex - 1 ] );
	ASSERT( (Ote*) ( ote->m_oteClass ) != Pointers.Nil );
	ote->BeNullTerminated();
	return reinterpret_cast<TypedOte<T>*>( ote );
}

// Declared in StString.h
template <class T>
TypedOte<T>* St::NewUninitializedNullTermObject( size_t byteSize )
{
	return ObjectMemory::NewUninitializedNullTermObject<T>( byteSize );
}

// Every string class that is allocated this way needs a line here
template TypedOte<Utf16String>* ObjectMemory::NewUninitializedNullTermObject<Utf16String>( size_t );
template TypedOte<AnsiString::MyType>* St::NewUninitializedNullTermObject<AnsiString::MyType>( size_t );
template TypedOte<Utf8String::MyType>* St::NewUninitializedNullTermObject<Utf8String::MyType>( size_t );

Ote* ObjectMemory::CopyElements( Ote* oteObj, size_t startingAt, size_t count )
{
	// Note that startingAt is expected to be a zero-based index
	ASSERT( startingAt >= 0 );
	Ote* oteSlice;

	if( oteObj->IsBytes() ) {
		BytesOte* oteBytes = reinterpret_cast<BytesOte*>( oteObj );
		size_t elementSizeShift = static_cast<size_t>( ObjectMemory::GetBytesElementSize( oteBytes ) );

		if( count == 0 || ( startingAt + count <= oteBytes->BytesSize() >> elementSizeShift ) ) {
			size_t objectSize = count << elementSizeShift;

			if( oteBytes->m_flags.weakOrZ ) {
				// TODO: Allocate the correct number of null term bytes based on the encoding
				auto newBytes = static_cast<VariantByteObject*>( AllocObject( objectSize + NullTermSize, oteSlice ) );
				// When copying strings, the slices has the same string class
				( oteSlice->m_oteClass = oteBytes->m_oteClass )->CountUp();
				memcpy( newBytes->m_fields, oteBytes->m_location->m_fields + ( startingAt << elementSizeShift ), objectSize );
				*reinterpret_cast<NullTermType*>( &newBytes->m_fields[ objectSize ] ) = 0;
				oteSlice->BeNullTerminated();
				return oteSlice;
			} else {
				VariantByteObject* newBytes = static_cast<VariantByteObject*>( AllocObject( objectSize, oteSlice ) );
				// When copying bytes, the slice is always a ByteArray
				oteSlice->m_oteClass = Pointers.ClassByteArray;
				oteSlice->BeBytes();
				memcpy( newBytes->m_fields, oteBytes->m_location->m_fields + ( startingAt << elementSizeShift ), objectSize );
				return oteSlice;
			}
		}
	} else {
		// Pointers
		PointersOte* otePointers = reinterpret_cast<PointersOte*>( oteObj );
		BehaviorOte* oteClass = otePointers->m_oteClass;
		InstanceSpecification instSpec = oteClass->m_location->m_instanceSpec;
		if( instSpec.indexable ) {
			startingAt += instSpec.fixedFields;

			if( count == 0 || ( startingAt + count ) <= otePointers->PointersSize() ) {
				size_t objectSize = SizeOfPointers( count );
				auto pSlice = static_cast<VariantObject*>( AllocObject( objectSize, oteSlice ) );
				// When copying pointers, the slice is always an Array
				oteSlice->m_oteClass = Pointers.ClassArray;
				VariantObject* pSrc = otePointers->m_location;
				for( size_t i = 0; i < count; i++ )
					CountUp( pSlice->m_fields[ i ] = pSrc->m_fields[ startingAt + i ] );
				return oteSlice;
			}
		}
	}

	return nullptr;
}

BytesOte* ObjectMemory::ShallowCopy( BytesOte* ote )
{
	ASSERT( ote->IsBytes() );

	// Copying byte objects is simple and fast
	VariantByteObject& bytes = *ote->m_location;
	BehaviorOte* classPointer = ote->m_oteClass;
	size_t objectSize = ote->SizeWithTerminator();

	Ote* copyPointer;
	// Allocate an uninitialized object ...
	VariantByteObject* pLocation = static_cast<VariantByteObject*>( AllocObject( objectSize, copyPointer ) );
	ASSERT( ( objectSize > ObjectHeap::MaxPooledSize && copyPointer->HeapSpace() == Spaces::Normal ) || copyPointer->HeapSpace() == Spaces::Pools );

	ASSERT( copyPointer->Size() == objectSize );
	// This set does not want to copy over the immutability bit - i.e. even if the original was immutable, the
	// copy will never be.
	copyPointer->SetSize( ote->Size() );
	copyPointer->m_flagsWord = ( copyPointer->m_flagsWord & ~OteFlags::WeakMask ) | ( ote->m_flagsWord & OteFlags::WeakMask );
	ASSERT( copyPointer->IsBytes() );
	copyPointer->m_oteClass = classPointer;
	classPointer->CountUp();

	// Copy the entire object over the other one, including any null terminator and object header
	memcpy( pLocation, &bytes, objectSize );

	return reinterpret_cast<BytesOte*>( copyPointer );
}

///////////////////////////////////////////////////////////////////////////////
// Virtual objects

// N.B. Like the other instantiate methods in ObjectMemory, this method for instantiating
// objects in virtual space (used for allocating Processes, for example), does not adjust
// the ref. count of the class, because this is often unecessary, and does not adjust the
// sizes to allow for fixed fields - callers must do this
VirtualOte* ObjectMemory::NewVirtualObject( BehaviorOte* classPointer, size_t initialSize, size_t maxSize )
{
#ifdef _DEBUG
	{
		ASSERT( IsBehavior( ToOop( classPointer ) ) );
		Behavior& behavior = *classPointer->m_location;
		ASSERT( behavior.IsIndexable() );
	}
#endif

	// Too large a size would overflow below
	SizeOfElements( std::max<size_t>( initialSize, maxSize ), sizeof( Oop ) );

	// Trim the sizes to acceptable bounds
	if( initialSize <= OopsPerPage )
		initialSize = OopsPerPage;
	else
		initialSize = RoundUp( initialSize, OopsPerPage );

	if( maxSize < initialSize )
		maxSize = initialSize;
	else
		maxSize = RoundUp( maxSize, OopsPerPage );

	// We have to allow for the virtual allocation overhead. The allocation function will add in
	// space for this. The maximum size should include this, the initial size should not
	initialSize -= sizeof( VirtualObjectHeader ) / sizeof( Oop );

	size_t byteSize = initialSize * sizeof( Oop );
	VariantObject* pLocation = static_cast<VariantObject*>( ObjectHeap::AllocateVirtual( maxSize * sizeof( Oop ), byteSize ) );
	if( pLocation ) {
		// No need to alter ref. count of process class, as it is sticky

		// Fill space with nils for initial values
		const Oop nil = Oop( Pointers.Nil );
		const size_t loopEnd = initialSize;
		for( size_t i = 0; i < loopEnd; i++ )
			pLocation->m_fields[ i ] = nil;

		Ote* ote = ObjectMemory::AllocateOop( static_cast<POBJECT>( pLocation ) );
		ote->SetSize( byteSize );
		ote->m_oteClass = classPointer;
		classPointer->CountUp();
		ote->m_flags = m_spaceOteBits[ static_cast<space_t>( Spaces::Virtual ) ];
		ASSERT( ote->IsPointers() );

		return reinterpret_cast<VirtualOte*>( ote );
	}

	return nullptr;
}

///////////////////////////////////////////////////////////////////////////////
// Low-level memory chunk (not object) management routines
//
//	#pragma auto_inline(on)
// #endif

#ifdef _DEBUG
static _CrtMemState CrtMemState;
void ObjectMemory::DumpStats()
{
	tracelock lock( Trace() );

	Trace() << std::endl
				<< L"Object Memory Statistics:" << std::endl
				<< L"------------------------------" << std::endl;

	CheckPoint();
	_CrtMemDumpStatistics( &CrtMemState );

	MemoryChecker::CheckPools();

	const ObjectHeap::PoolTotals pools = ObjectHeap::DumpPools();

	size_t objectWaste = 0;
	size_t totalObjects = 0;
	const Ote* pEnd = ObjectTable::End();
	for( Ote* ote = ObjectTable::Begin(); ote < pEnd; ote++ ) {
		if( !ote->IsFree() ) {
			totalObjects++;
			if( ote->HeapSpace() == Spaces::Pools ) {
				size_t size = ote->SizeWithTerminator();
				size_t chunkSize = RoundUp( size, ObjectHeap::PoolGranularity );
				objectWaste += chunkSize - size;
			}
		}
	}

	size_t wastePercentage = ( pools.chunks - pools.freeChunks ) == 0
								 ? 0
								 : size_t( double( objectWaste ) /
										   double( pools.chunks - pools.freeChunks ) * 100.0 );

	Trace() << L"===============================================" << std::endl;
	TRACE( L"Total objects	= %d\n"
		   "Total pool objs	= %d\n"
		   "Total chunks		= %d\n"
		   "Total Pages		= %d\n"
		   "Total Allocs		= %d\n"
		   "Total allocated	= %d\n"
		   "Page Waste		= %d bytes\n"
		   "Object Waste		= %d bytes (avg 0.%d)\n"
		   "Total Waste		= %d\n"
		   "Total free chks	= %d\n"
		   "Total Free		= %d bytes\n",
		   totalObjects,
		   pools.chunks - pools.freeChunks,
		   pools.chunks,
		   pools.pages,
		   pools.allocations,
		   pools.pages * PageSize,
		   pools.pageWaste,
		   objectWaste, wastePercentage,
		   pools.pageWaste + objectWaste,
		   pools.freeChunks,
		   pools.freeBytes );
}

void ObjectMemory::CheckPoint()
{
	_CrtMemCheckpoint( &CrtMemState );
}

#endif
