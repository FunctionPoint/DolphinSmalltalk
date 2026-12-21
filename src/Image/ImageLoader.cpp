/******************************************************************************

	File: ImageLoader.cpp

	Description:

	The loading of the image from its file (class ImageLoader, ImageLoader.h)

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ImageLoader.h"
#include "ObjectHeap.h"
#include "ObjectTable.h"
#include "ConstantSpace.h"
#include "Interpreter.h"
#include "RcVm.h"

// Smalltalk classes
#include "StProcess.h"
#include "StString.h"
#include "StCharacter.h"
#include "StClassDescription.h"
#include "ErrorReport.h"
#include "ObjectPrinter.h"

using namespace St;

ImageLoader::ImageLoader( ImageFile& imageFile ) :
	m_file( imageFile ),
	m_header( *imageFile.Header() )
{
}

bool ImageLoader::Load()
{
#ifdef _DEBUG
	Trace() << L"Loading image: '" << m_file.FileName() << L"'" << std::endl;
	ULONGLONG dwStartTicks = GetTickCount64();
#endif

	ObjectMemory::SetIdentityHashSeed( m_header.nNextIdHash );

	// Allocate sufficient object table space for the number of objects in the image
	// and a bit extra for working space, which can grow to at least the maximum size in the header
	constexpr int otSlop = 3;
	if( !ObjectTable::Allocate( m_header.nMaxTableSize, m_header.nTableSize + ( ObjectMemory::PageSize * otSlop / sizeof( Ote ) ) ) )
		return false;

	if( !LoadObjectTable() )
		return false;

	const size_t dataStart = m_file.Position();
	if( !LoadPermanentObjects() || !LoadObjects() )
		return false;

	// The checksum is the size of the objects' data, of which the image file
	// has the lower 4 bytes
	const uint32_t nDataRead = static_cast<uint32_t>( m_file.Position() - dataStart );
	uint32_t nCheckSum;
	if( !m_file.Read( &nCheckSum, sizeof( nCheckSum ) ) )
		return false;
	if( nDataRead != nCheckSum ) {
		ErrorReport::Report( IDP_CORRUPT_IMAGE, nDataRead, nCheckSum );
		return false;
	}

	FixProcesses();

	_Pointers.ImageVersionMajor = IntegerObjectOf( m_header.versionMs );
	_Pointers.ImageVersionMinor = IntegerObjectOf( m_header.versionLs );

	// The constant space is complete
	ConstantSpace::MakeReadOnly();

	// Perform some consistency checks to be sure this image matches the VM
	ASSERT( ( reinterpret_cast<const Behavior*>( _Pointers.ClassMetaclass->m_oteClass->m_location ) )->FixedFields() >= MetaClass::FixedSize );

#ifdef _DEBUG
	Trace() << L"Image loaded, load time=" << GetTickCount64() - dwStartTicks << L"mS" << std::endl;
#endif

	return true;
}

bool ImageLoader::LoadObjectTable()
{
	ASSERT( m_header.nTableSize > ObjectTable::NumPermanent );
	return m_file.Read( ObjectTable::Begin(), m_header.nTableSize * sizeof( Ote ) );
}

bool ImageLoader::LoadPermanentObjects()
{
	ASSERT( m_header.nGlobalPointers == NumPointers );

	// The constant space is all zeros when the process starts, and an image is
	// loaded only once, so the space between the objects needs no clearing

#ifdef _DEBUG
	size_t cbPerm = 0;
#endif
	uint8_t* pNextConst = reinterpret_cast<uint8_t*>( &_Pointers );
	size_t i;
	for( i = 0; i < ObjectTable::NumPermanent; i++ ) {
		VariantObject* pConstObj = reinterpret_cast<VariantObject*>( pNextConst );

		Ote* ote = ObjectTable::At( i );
		const size_t byteSize = ote->Size() + ( ote->IsNullTerminated() ? NullTermSize : 0 );
		if( byteSize > 0 ) {
			if( !m_file.Read( &( pConstObj->m_fields ), byteSize ) )
				return false;
		} else {
			pConstObj = NULL;
		}

#ifdef _DEBUG
		cbPerm += byteSize;
#endif
		pNextConst += ObjectMemory::RoundUp( byteSize, sizeof( Oop ) );

		ObjectMemory::MarkObject( ote );
		ote->m_location = pConstObj;

		ote->BeSticky();
		FixObject( ote );
#ifdef _DEBUG
		CheckReferences( ote );
#endif
	}

#ifdef _DEBUG
	Trace() << i << L" permanent objects loaded totalling " << cbPerm << L" bytes" << std::endl;
#endif

	memcpy( const_cast<VmPointers*>( &Pointers ), &_Pointers, sizeof( Pointers ) );

	return true;
}

bool ImageLoader::LoadObjects()
{
	ObjectTable::InitializeFreeList( m_header.nTableSize );

#ifdef _DEBUG
	size_t numObjects = ObjectTable::NumPermanent;
#endif

	const Ote* pEnd = ObjectTable::At( m_header.nTableSize );
	for( Ote* ote = ObjectTable::At( ObjectTable::NumPermanent ); ote < pEnd; ote++ ) {
		if( !ote->IsFree() ) {
			const size_t byteSize = ote->Size() + ( ote->IsNullTerminated() ? NullTermSize : 0 );

			Object* pBody;

			// Allocate space for the object, and copy into that space
			if( ote->HeapSpace() == Spaces::Virtual ) {
				uint32_t maxAlloc;
				if( !m_file.Read( &maxAlloc, sizeof( maxAlloc ) ) )
					return false;

				ASSERT( maxAlloc >= byteSize );
				pBody = ObjectHeap::AllocateVirtual( maxAlloc, byteSize );
				ote->m_location = pBody;
				if( ote->m_oteClass == _Pointers.ClassProcess )
					m_processes.push_back( reinterpret_cast<ProcessOte*>( ote ) );
			} else {
				pBody = Allocate( ote, byteSize );
			}

			ObjectMemory::MarkObject( ote );
			if( !m_file.Read( pBody, byteSize ) )
				return false;

			FixObject( ote );

#ifdef _DEBUG
			CheckReferences( ote );
			numObjects++;
#endif
		} else {
			ObjectTable::AddFree( ote );
		}
	}

#ifdef _DEBUG
	const size_t numFree = ObjectTable::CountFree();
	ASSERT( numObjects + numFree == ObjectTable::Size() );
	Trace() << std::dec << numObjects << L", " << numFree << L" free" << std::endl;
#endif

	return true;
}

Object* ImageLoader::Allocate( Ote* ote, size_t size )
{
	Object* pObj;
	if( size <= ObjectHeap::MaxSmallSize ) {
		// Allocate from one of the memory pools
		pObj = static_cast<POBJECT>( ObjectHeap::AllocateSmall( size ) );
		ote->m_flags.space = static_cast<space_t>( Spaces::Pools );
	} else {
		// Normal space and other spaces allocated from heap (may not be too many)
		pObj = static_cast<POBJECT>( ObjectHeap::AllocateLarge( size ) );
		ote->m_flags.space = static_cast<space_t>( Spaces::Normal );
	}

	ote->m_location = pObj;
	return pObj;
}

void ImageLoader::FixObject( Ote* ote )
{
	if( ote->m_oteClass == _Pointers.ClassExternalHandle ) {
		// All ExternalHandles are automatically nulled on image load.
		memset( ote->m_location, 0, ote->Size() );
	}
}

#ifdef _DEBUG
void ImageLoader::CheckReferences( const Ote* ote ) const
{
	CheckOop( ToOop( ote->m_oteClass ) );
	if( ote->IsPointers() ) {
		const VariantObject* obj = reinterpret_cast<const PointersOte*>( ote )->m_location;
		for( size_t i = 0; i < ote->PointersSize(); i++ )
			CheckOop( obj->m_fields[ i ] );
	}
}

void ImageLoader::CheckOop( Oop oop ) const
{
	assert( IsIntegerObject( oop ) ||
			( oop >= ToOop( ObjectTable::Begin() ) &&
			  oop % sizeof( Ote ) == 0 &&
			  oop / sizeof( Ote ) <= m_header.nTableSize ) );
}
#endif

void ImageLoader::FixProcesses()
{
	for( ProcessOte* oteProcess : m_processes )
		oteProcess->m_location->PostLoadFix( oteProcess );
	m_processes.clear();
}
