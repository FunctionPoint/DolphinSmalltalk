#pragma once

/******************************************************************************

	File: StByteArray.h

	Description:

	VM representation of Smalltalk ByteArray class.

	N.B. The representation of this class must NOT be changed.

******************************************************************************/

#include "StCollection.h"

// Turn off warning about zero length arrays
#pragma warning( disable : 4200 )

namespace St {
class ByteArray : public ArrayedCollection
{
public:
	uint8_t m_elements[];

	static ByteArrayOte* New( size_t size );
	static ByteArrayOte* New( size_t size, const void* pBytes );
	static ByteArrayOte* NewWithRef( size_t size, const void* pBytes );
};
} // namespace St
