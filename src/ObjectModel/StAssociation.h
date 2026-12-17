#pragma once

/******************************************************************************

	File: StAssociation.h

	Description:

	VM representation of Smalltalk Point class.

	N.B. The class here defined is well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StObject.h"

namespace St {

class VariableBinding // : public Object
{
public:
	OteRef<StringOte> m_key;
	Oop m_value;

	static constexpr size_t KeyIndex = Object::FixedSize;
	static constexpr size_t ValueIndex = KeyIndex + 1;
	static constexpr size_t FixedSize = ValueIndex + 1;
};

} // namespace St
