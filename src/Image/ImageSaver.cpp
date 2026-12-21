/******************************************************************************

	File: ImageSaver.cpp

	Description:

	The saving of the image to a file (class ImageSaver, ImageSaver.h)

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ImageSaver.h"
#include "ObjectMemory.h"
#include "ObjectTable.h"
#include "Interpreter.h"

using namespace St;

_PrimitiveFailureCode ImageSaver::Save( const wchar_t* fileName, bool backup, size_t maxObjects )
{
	if( !fileName )
		return _PrimitiveFailureCode::InvalidParameter1;

	if( maxObjects == 0 )
		maxObjects = ObjectTable::MaxSize();

	if( maxObjects < ObjectTable::Size() + ObjectTable::MinHeadroom )
		return _PrimitiveFailureCode::InvalidParameter4;

	if( maxObjects > ObjectTable::MaxSizeLimit )
		return _PrimitiveFailureCode::NoMemory;

	if( !m_file.Open( fileName, backup ) )
		return _PrimitiveFailureCode::Failed;

#ifdef _DEBUG
	Trace() << L"Saving image to '" << fileName << L"' ..." << std::endl;
	ULONGLONG dwStartTicks = GetTickCount64();
#endif

	FillInHeader( maxObjects );

	const bool bSaved = Write() && m_file.Commit();

#ifdef _DEBUG
	Trace() << L" done (" << ( bSaved ? L"Succeeded" : L"Failed" ) << L"), save time " << GetTickCount64() - dwStartTicks << L"mS" << std::endl;
#endif

	return bSaved ? _PrimitiveFailureCode::NoError : _PrimitiveFailureCode::Unsuccessful;
}

void ImageSaver::FillInHeader( size_t maxObjects )
{
	VS_FIXEDFILEINFO versionInfo;
	ModuleInfo::VmVersion( versionInfo );

	m_header.versionMs = versionInfo.dwProductVersionMS;
	SmallInteger imageVersionMinor = IsIntegerObject( _Pointers.ImageVersionMinor ) ? IntegerValueOf( _Pointers.ImageVersionMinor ) : 0;
	m_header.versionLs = imageVersionMinor == 0 ? LOWORD( versionInfo.dwProductVersionLS ) << 16 : static_cast<DWORD>( imageVersionMinor );

	m_header.nGlobalPointers = NumPointers;

	// Saving down current hash counter is not 100% necessary, but ensures
	// consistent behavior each time image is loaded.
	m_header.nNextIdHash = ObjectMemory::IdentityHashSeed();

	// User may have modified max table size
	m_header.nMaxTableSize = static_cast<uint32_t>( maxObjects );

	m_header.nTableSize = static_cast<uint32_t>( UsedTableSize() );
	ASSERT( m_header.nTableSize > ObjectTable::NumPermanent + 1 );
}

bool ImageSaver::Write()
{
	ZeroCountTable::Empty( Interpreter::m_registers.m_stackPointer );
	const bool bResult = m_file.WriteHeader( m_header ) &&
						 WriteObjectTable() &&
						 WriteObjects();
	ZeroCountTable::Populate( Interpreter::m_registers.m_stackPointer );
	return bResult;
}

bool ImageSaver::WriteObjectTable()
{
	// This includes the free entries
	return m_file.Write( ObjectTable::Begin(), sizeof( Ote ) * m_header.nTableSize );
}

bool ImageSaver::WriteObjects()
{
#ifdef _DEBUG
	size_t numObjects = 0;
	size_t nFree = 0;
#endif

	size_t dataSize = 0;
	const Ote* pEnd = ObjectTable::At( m_header.nTableSize ); // Loop invariant
	for( Ote* ote = ObjectTable::Begin(); ote < pEnd; ote++ ) {
		if( !ote->IsFree() ) {
#ifdef _DEBUG
			numObjects++;
#endif

			POBJECT obj = ote->m_location;

			if( ote->HeapSpace() == Spaces::Virtual ) {
				// Of the header, only the maximum size is saved, in 4 bytes
				// before the object's data
				const uint32_t maxAlloc = static_cast<uint32_t>( static_cast<VirtualObject*>( obj )->Header()->MaxAllocation() );
				if( !m_file.Write( &maxAlloc, sizeof( maxAlloc ) ) )
					return false;
				dataSize += sizeof( maxAlloc );
			}

			size_t bytesToWrite = ote->Size() + ( ote->IsNullTerminated() ? NullTermSize : 0 );
			if( !m_file.Write( obj, bytesToWrite ) )
				return false;
			dataSize += bytesToWrite;
		} else {
#ifdef _DEBUG
			nFree++;
#endif
		}
	}

#ifdef _DEBUG
	Trace() << numObjects << L" objects saved totalling " << std::dec << dataSize
			<< L" bytes, " << nFree << L" free OTEs"
			<< std::endl;
#endif

	// Append the amount of data written as a checksum, of which 4 bytes are
	// saved, whatever the size
	const uint32_t checkSum = static_cast<uint32_t>( dataSize );
	return m_file.Write( &checkSum, sizeof( checkSum ) );
}

size_t ImageSaver::UsedTableSize()
{
	const Ote* pOt = ObjectTable::Begin();
	assert( pOt );
	size_t size = ObjectTable::Size();
	while( pOt[ size - 1 ].IsFree() ) {
		ASSERT( size > 1 );
		size--;
	}
	return size;
}
