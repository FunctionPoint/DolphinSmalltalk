/******************************************************************************

	File: StVirtualObject.cpp

	Description:

	The implementation of classes VirtualObjectHeader and VirtualObject
	(StVirtualObject.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "StVirtualObject.h"

using namespace St;

///////////////////////////////////////////////////////////////////////////////
// VirtualObjectHeader

void VirtualObjectHeader::FxSave()
{
	m_bFxSaved = TRUE;
	_fxsave( m_fxSaveArea );
}

bool VirtualObjectHeader::FxRestore()
{
	if( m_bFxSaved ) {
		_fxrstor( m_fxSaveArea );
		return true;
	} else
		return false;
}

size_t VirtualObjectHeader::CurrentAllocation()
{
	MEMORY_BASIC_INFORMATION mbi;
	VERIFY( ::VirtualQuery( this, &mbi, sizeof( mbi ) ) == sizeof( mbi ) );
	ASSERT( mbi.AllocationBase == this );
	ASSERT( mbi.BaseAddress == mbi.AllocationBase );
	ASSERT( mbi.AllocationProtect == PAGE_NOACCESS );
	ASSERT( mbi.Protect == PAGE_READWRITE );
	ASSERT( mbi.State == MEM_COMMIT );
	ASSERT( mbi.Type == MEM_PRIVATE );
	return mbi.RegionSize;
}

void VirtualObjectHeader::SetCurrentAllocation( size_t size )
{
	ASSERT( size == CurrentAllocation() );
	size;
}

size_t VirtualObjectHeader::MaxAllocation()
{
	return m_maxAlloc;
}

void VirtualObjectHeader::SetMaxAllocation( size_t maxAlloc )
{
	ASSERT( maxAlloc <= UINT32_MAX );
	m_maxAlloc = static_cast<uint32_t>( maxAlloc );
}

///////////////////////////////////////////////////////////////////////////////
// VirtualObject

VirtualObjectHeader* VirtualObject::Header()
{
	return reinterpret_cast<VirtualObjectHeader*>( this ) - 1;
}
