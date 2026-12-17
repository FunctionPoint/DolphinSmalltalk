#pragma once

/******************************************************************************

	File: StCollection.h

	Description:

	VM representation of Smalltalk abstract collection classes.

	N.B. Some of the classes here defined are well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StObject.h"

namespace St {
class Collection : public Object
{
public:
	static constexpr size_t FixedSize = 0; // FixedSize does not include Header
};

class SequenceableCollection : public Collection
{
};

class ArrayedCollection : public SequenceableCollection
{
};
} // namespace St
