#pragma once

/******************************************************************************

	File: StMemoryManager.h

	Description:

	VM representation of Smalltalk MemoryManager class.

	N.B. The class here defined is well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StObject.h"
#include "StProcess.h"

namespace St {
class MemoryManager //: public Object
{
public:
	OteRef<ProcessOte> m_finalizer;	  // Finalization process
	OteRef<SemaphoreOte> m_lastRequests; // Semaphore to signal objects requiring finalization are waiting
	OteRef<Ote> m_hospice;				  // Finalization queue (home for dying objects)
	Oop m_hospiceHighWater;		  // High water level for hospice
	Oop m_maxObjects;			  // Implied by OT virtual memory reservation
	OteRef<ProcessOte> m_undertaker;	  // Undertaker process sends #elementsExpired: messages to bereaved
	OteRef<SemaphoreOte> m_bereavements; // Semaphore to signal bereaved queue not empty
	OteRef<Ote> m_bereaved;			  // Queue of bereaved weaklings
	OteRef<Ote> m_bereavedHighWater;	  // High water level for bereavement queue
	Oop m_gcInterval;			  // Interval (mS) before next idle GC
	OteRef<Ote> m_lastGcTime;			  // Millisecond clock at last GC (uint32_t)
	Oop m_lastGcDuration;		  // mS to perform last GC
	Oop m_objectHeaderSize;		  // Size in bytes of object header (as SmallInteger)
};
} // namespace St
