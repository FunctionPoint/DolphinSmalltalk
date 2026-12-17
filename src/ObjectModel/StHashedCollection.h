#pragma once

/******************************************************************************

	File: StHashedCollection.h

	Description:

	VM representation of Smalltalk collection classes.

	N.B. Some of the classes here defined are well known to the VM, and must not
	be modified in the image.

	The VM doesn't care about the implementation of dictionaries really, and
	only represent it here because we do care about the implementation
	of MethodDictionary

******************************************************************************/

#include "StCollection.h"

namespace St {
class SetBase : public Collection
{
public:
	Oop m_tally;

	static constexpr size_t TallyIndex = Collection::FixedSize;
	static constexpr size_t FixedSize = TallyIndex + 1;
};

class Set : public SetBase
{
public:
	Oop m_elements[];
};

class MethodDictionary : public SetBase
{
public:
	OteRef<ArrayOte> m_methods;	  // Offset 1 (MethodArrayIndex) - External Array of values (see inherited m_elements)
	OteRef<SymbolOte> m_selectors[]; // Offset 2 (SelectorStart) - Internal array of keys

	static constexpr size_t MethodArrayIndex = SetBase::FixedSize;
	static constexpr size_t FixedSize = MethodArrayIndex + 1;
};
} // namespace St
