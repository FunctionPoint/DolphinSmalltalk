#pragma once

// FinalizationQueues.h: the queues of objects waiting for finalization, and of weak objects that have lost
// references (bereavements), which the image's finalizer and undertaker processes empty (FinalizationQueues.cpp).
// The queues' buffers are the Arrays Pointers.FinalizeQueue and Pointers.BereavementQueue, which the image saves.
// Part of VirtualMachine, which owns it
// (VirtualMachine::Current().Finalization()).

#include "OopQueue.h"

class FinalizationQueues
{
public:
	FinalizationQueues() = default;
	FinalizationQueues( const FinalizationQueues& ) = delete;
	FinalizationQueues& operator=( const FinalizationQueues& ) = delete;

	// Number of entries in the bereavement queue per object (one for the object, the other the loss count)
	static constexpr size_t OopsPerBereavementEntry = 2;

	// Use the image's queue Arrays
	void Initialize();

	// Update the queues after a compacting GC has moved objects
	void OnCompact();

	// Queue an object that has had a temporary reprieve, so that it can fulfill its last requests (the queue is FILO).
	// This one doesn't signal the finalizer: the GC queues many objects at once, then calls ScheduleFinalization.
	void QueueForFinalization( Ote* ote );
	// Queue an object for finalization and signal the finalizer; raises a HospiceCrisis interrupt when the queue
	// reaches highWater
	void QueueForFinalization( Ote* ote, SmallUinteger highWater );

	// Queue a weak object that has lost losses references (a SmallInteger)
	void QueueForBereavement( Ote* ote, Oop losses );

	// After a GC: signal the undertaker and finalizer processes if they have work, and raise a HospiceCrisis interrupt
	// if the finalization queue is at or above the memory manager's high water mark
	void ScheduleFinalization();

	// Remove a request from the finalization queue and answer it (nil if none is pending)
	Ote* DequeueForFinalization();

	// Move the next bereavement into out (an Array of OopsPerBereavementEntry slots), and answer true, or false if
	// there is none
	Ote* DequeueBereaved( St::VariantObject* out );

private:
	static constexpr size_t FinalizeQueueGrowth = 128;
	static constexpr size_t BereavementQueueGrowth = 64;

	OopQueue<Ote*> m_finalizations; // Queue of objects requiring finalization
	OopQueue<Oop> m_bereavements;   // Queue of weakly referencing objects which have suffered bereavements
};
