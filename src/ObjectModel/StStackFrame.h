#pragma once

/******************************************************************************

	File: StStackFrame.h

	Description:

	VM representation of Smalltalk stack frames (not real objects),

******************************************************************************/

#include "StContext.h"
#include "StMethod.h"

namespace St {
// Stack frame layout - not a real object. Its members map the frame in memory, so they stay public.
class StackFrame
{
public:
	// A frame refers to places in the stack by their one-based index in the stack
	// of its Process, as a SmallInteger: Process::SlotAt, FrameAt and IndexOf
	// convert between an index and an address.

	OteRef<MethodOte> m_method; // Oop of method for which this frame is an activation
	Oop m_environment;	 // Oop of Environment object, if any, otherwise SmallInteger zero
	Oop m_caller;		 // Stack index of sending StackFrame, or zero for a process's first frame
	Oop m_ip;			 // Index into byte codes of method
	Oop m_sp;			 // Stack index of top of stack for this frame (zero while it is active)
	Oop m_bp;			 // Stack index of the first argument; the receiver is in the slot below it

	void SetInstructionPointer( SmallInteger nOffset );
	BOOL IsBlockFrame() const;
	BOOL HasContext() const;
};
} // namespace St
