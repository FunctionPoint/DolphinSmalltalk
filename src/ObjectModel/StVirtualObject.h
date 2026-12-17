#pragma once

/******************************************************************************

	File: StVirtualObject.h

	Description:

	VM representation of virtual memory (i.e. dynamically expandable) object
	base class.

	N.B. The classes here defined are well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StObject.h"

class OverlappedCall;

namespace St {
class VirtualObjectHeader
{
public:
	void FxSave();
	bool FxRestore();

	size_t CurrentAllocation();
	void SetCurrentAllocation( size_t size );
	size_t MaxAllocation();
	void SetMaxAllocation( size_t maxAlloc );

	// The overlapped call of a Process, or null. It is here because a pointer
	// doesn't fit in a field of the Process. Only the object itself is saved in
	// the image.
	OverlappedCall* m_overlappedCall;

private:
	// The maximum size is 4 bytes, as in the image file, where the save writes
	// it before the object's data
	uint32_t m_maxAlloc;
	BOOL m_bFxSaved;
	// _fxsave and _fxrstor need a 16-byte aligned area
	alignas( 16 ) uint8_t m_fxSaveArea[ 512 ];
};

class VirtualObject : public Object
{
public:
	VirtualObjectHeader* Header();
};
} // namespace St
