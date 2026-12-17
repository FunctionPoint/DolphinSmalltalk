#pragma once

/******************************************************************************

	File: StContext.h

	Description:

	VM representation of Smalltalk Context class used for MethodContexts
	and BlockClosures.

	N.B. The classes here defined are well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "Ote.h"
#include "StObject.h"
#include "StBlockClosure.h"

// Turn off warning about zero length arrays
#pragma warning( disable : 4200 )

namespace St {
class Context : public Object
{
public:
	// Outer environment, or SmallInteger frame pointer if a method env.
	union {
		Oop m_frame;
		OteRef<Ote> m_outer;
	};
	OteRef<BlockOte> m_block;
	Oop m_tempFrame[]; // Environment temps only - args always in Process stack

	// The environment pool must contain fixed size objects, so choose a suitable maximum number of
	// temps permissible; very uncommonly exceed even 1 environment (shared) temporaries
	// In fact quite often there are none since the Context is required just to support a ^-return
	static constexpr size_t MaxEnvironmentTemps = 1;

	static constexpr size_t OuterIndex = Object::FixedSize;
	static constexpr size_t BlockIndex = OuterIndex + 1;
	static constexpr size_t FixedSize = BlockIndex + 1;

	static constexpr size_t TempFrameStart = FixedSize;

	static ContextOte* New( size_t tempCount, Oop oopOuter );

	BOOL IsBlockContext() const;
};
} // namespace St
