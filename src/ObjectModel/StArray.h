#pragma once

/******************************************************************************

	File: StArray.h

	Description:

	VM representation of Smalltalk Array class.

	N.B. The representation of this class must NOT be changed.

******************************************************************************/

#include "StCollection.h"

// Turn off warning about zero length arrays
#pragma warning( disable : 4200 )

namespace St {
class Array : public ArrayedCollection
{
public:
	Oop m_elements[]; // Variable length array of data

	static ArrayOte* New( size_t size );
	static ArrayOte* NewUninitialized( size_t size );
};
} // namespace St
