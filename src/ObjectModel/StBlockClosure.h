#pragma once

/******************************************************************************

	File: StBlockClosure.h

	Description:

	VM representation of Smalltalk block objects

	N.B. The classes here defined are well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "VmPointers.h"
#include "StMethod.h"
#include "StBlockInfo.h"

namespace St {
class BlockClosure : public Object
{
public:
	// Outer environment, or SmallInteger frame pointer if a method env.
	OteRef<Ote> m_outer;
	OteRef<MethodOte> m_method;
	Oop m_initialIp;
	BlockInfo m_info;
	Oop m_receiver;
	Oop m_copiedValues[];

public:
	// The pool must contain fixed size objects, so choose a suitable maximum number of
	// copied values permissible; very uncommonly exceed 2 (see Util class>>blockStats)
	static constexpr size_t MaxCopiedValues = 4;

	static constexpr size_t OuterIndex = Object::FixedSize;
	static constexpr size_t MethodIndex = OuterIndex + 1;
	static constexpr size_t InitialIpIndex = MethodIndex + 1;
	static constexpr size_t InfoIndex = InitialIpIndex + 1;
	static constexpr size_t ReceiverIndex = InfoIndex + 1;
	static constexpr size_t FixedSize = ReceiverIndex + 1;
	static constexpr size_t TempFrameStart = FixedSize;

	SmallUinteger InitialIp() const;
	size_t CopiedValuesCount( BlockOte* myOte ) const;
	stacktempcount_t StackTempsCount() const;
	envtempcount_t EnvTempsCount() const;
	methodargcount_t ArgumentCount() const;
	bool IsClean( BlockOte* ote ) const;
};
} // namespace St
