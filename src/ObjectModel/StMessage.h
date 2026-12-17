#pragma once

/******************************************************************************

	File: StMessage.h

	Description:

	VM representation of Smalltalk Message class.

	N.B. The class here defined is well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StObject.h"

namespace St {
class Message // : public Object
{
public:
	OteRef<SymbolOte> m_selector;
	OteRef<ArrayOte> m_args;

	static constexpr size_t MessageSelectorIndex = Object::FixedSize;
	static constexpr size_t MessageArgumentsIndex = MessageSelectorIndex + 1;
	static constexpr size_t FixedSize = MessageArgumentsIndex + 1;

	static MessageOte* New();
	static MessageOte* NewUninitialized();
};
} // namespace St
