#pragma once

/******************************************************************************

	File: StProcess.h

	Description:

	VM representation of execution related Smalltalk classes.

	N.B. The classes here defined are well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StVirtualObject.h"
#include "StStackFrame.h"

// Declare forward references
class Registers;
class OverlappedCall;

namespace St {
// Really a subclass of Link, but VM doesn't care about that
class Process : public Object
{
public:
	// Really a member of Link superclass
	OteRef<ProcessOte> m_nextLink;
	// The stack index of the active frame when the process was switched out, or
	// nil if it has terminated
	Oop m_suspendedFrame;
	Oop m_priority;
	OteRef<LinkedListOte> m_myList;
	Oop m_callbackDepth;
	Oop m_unused1;
	Oop m_unused2;
	Oop m_fpControl;
	OteRef<SemaphoreOte> m_waitOverlap;
	// Not nil if the process has an overlapped call, which holds a reference to
	// the process. The call itself is in the header (GetOverlappedCall).
	Oop m_thread;

private:
	// Process contains these additional fields after this point, but we do not access them from the VM
	OteRef<Ote> m_exceptionEnvironment;
	Oop m__alreadyPrinted;
	Oop m_reserved1;
	OteRef<Ote> m_debugger;
	OteRef<Ote> m_name; // Note this can be an Oop, but normally isn't
	Oop m_reserved2;

public:
	Oop m_stack[];

	// The places in the stack that a frame, a Context and m_suspendedFrame refer
	// to are held as their one-based index in m_stack, a SmallInteger, with zero
	// for none. So they don't depend on where the process is in memory. The
	// SmallInteger n is the Oop 2n+1, so a slot's address is the Oop times half
	// the size of a slot, plus something that depends on the process only
	// (StackBias). These three run
	// for every send and return, so they are __forceinline.

	// The address of the stack slot with an index
	__forceinline Oop* SlotAt( Oop index ) const
	{
		assert( IsIntegerObject( index ) );
		return reinterpret_cast<Oop*>( StackBias() + static_cast<uintptr_t>( index ) * ( sizeof( Oop ) / 2 ) );
	}

	// The address of the frame that starts at the stack slot with an index
	__forceinline StackFrame* FrameAt( Oop index ) const
	{
		return reinterpret_cast<StackFrame*>( SlotAt( index ) );
	}

	// The index of the stack slot (or frame) at an address in the stack
	__forceinline Oop IndexOf( const void* slot ) const
	{
		assert( slot >= m_stack - 1 );
		return static_cast<Oop>( ( reinterpret_cast<uintptr_t>( slot ) - StackBias() ) / ( sizeof( Oop ) / 2 ) );
	}

	// The same, as a number rather than an Oop
	SmallUinteger IndexOfSp( const Oop* sp ) const;

	// Floating point state. Each process has its own FP settings (exception
	// masks, rounding, precision), as the CPU keeps one set for the thread that
	// runs all the processes.

	// Clear pending FP exceptions and load the process's control word
	// (m_fpControl): for a new process, after an FP fault, and in an overlapped
	// call's thread
	void ResetFp() const;
	// Restore the FP state saved when the process was switched out, or reset it
	// if none was saved
	void RestoreFp() const;
	// Save the whole FP state (FXSAVE) in the process's header, when it is
	// switched out
	void SaveFp();

	void ClearList();
	void BasicClearNext();
	void ClearSuspendedFrame();
	void IncrementCallbackDepth();
	void DecrementCallbackDepth();

	// Helpers for overlapped calls
	void NewOverlapSemaphore();
	void ClearOverlappedCall();

	// Used when loading the image (ImageLoader): forget the overlapped call and
	// the callbacks that were running when it was saved, and check the stack
	void PostLoadFix( ProcessOte* oteThis );

#ifdef _DEBUG
	bool IsValid();
#endif

	SmallUinteger StackSize( ProcessOte* oteMe );
	VirtualObjectHeader* Header() const;
	Oop Name() const;
	bool IsWaiting() const;
	bool IsWaitingOn( const LinkedListOte* oteList ) const;
	bool IsReady() const;
	LinkedListOte* SuspendingList() const;
	void SetSuspendingList( LinkedListOte* oteList );
	ProcessOte* Next() const;
	void BasicSetNext( ProcessOte* oteNext );
	void SetNext( ProcessOte* oteNext );
	Oop SuspendedFrame() const;
	void SetSuspendedFrame( Oop intPointer );
	// The process's FP control word, in _control87 form (its fpControl)
	unsigned int FpControl() const;
	SmallUinteger Priority() const;
	void SetPriority( SmallUinteger priority );
	SmallUinteger CallbackDepth() const;
	OverlappedCall* GetOverlappedCall() const;
	void SetOverlappedCall( OverlappedCall* call );
	SemaphoreOte* OverlapSemaphore() const;

private:
	// The first slot's index is 1, the Oop 3
	__forceinline uintptr_t StackBias() const
	{
		return reinterpret_cast<uintptr_t>( m_stack ) - 3 * ( sizeof( Oop ) / 2 );
	}
};

class LinkedList : public SequenceableCollection
{
public:
	OteRef<ProcessOte> m_firstLink;
	OteRef<ProcessOte> m_lastLink;

	static constexpr size_t FirstLinkIndex = SequenceableCollection::FixedSize;
	static constexpr size_t LastLinkIndex = FirstLinkIndex + 1;
	static constexpr size_t FixedSize = LastLinkIndex + 1;

	bool IsEmpty();
	void AddLast( ProcessOte* aLink );
	ProcessOte* RemoveFirst();
	ProcessOte* Remove( ProcessOte* aLink );
};

class Semaphore : public LinkedList
{
public:
	Oop m_excessSignals;

	static constexpr size_t ExcessSignalsIndex = LinkedList::FixedSize;

	static SemaphoreOte* New( SmallInteger sigs = 0 );

	DWORD Wait( SemaphoreOte* oteThis, ProcessOte* oteProcess, int nTimeout );
};

// ProcessorScheduler has a single instance "Processor" (a global variable)
class ProcessorScheduler //: public Object
{
public:
	OteRef<ArrayOte> m_processLists; // N.B. An array of lists
	OteRef<ProcessOte> m_activeProcess;
	OteRef<SemaphoreOte> m_pendingReturns;
	OteRef<Ote> m_comStubs;
	Oop m_unused;
	OteRef<SemaphoreOte> m_pendingTerms;

	static constexpr size_t ProcessListsIndex = Object::FixedSize;
	static constexpr size_t ActiveProcessIndex = ProcessListsIndex + 1;
	static constexpr size_t PendingReturns = ActiveProcessIndex + 1;
	static constexpr size_t ComStubsIndex = PendingReturns + 1;
	static constexpr size_t Reserved1 = ComStubsIndex + 1;
	static constexpr size_t PendingTermsIndex = Reserved1 + 1;
	static constexpr size_t FixedSize = PendingTermsIndex + 1;

#ifdef _DEBUG
	bool IsValid();
#endif
};
} // namespace St
