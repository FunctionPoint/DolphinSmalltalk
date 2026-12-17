#pragma once

/******************************************************************************

	File: StStream.h

	Description:

	VM representation of Smalltalk Stream classes. VM requires knowledge of
	these in order to implement the stream primitives.

	N.B. The classes here defined are well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StObject.h"

namespace St {
class Stream // : public Object
{
public:
	static constexpr size_t FixedSize = Object::FixedSize;
};

class PositionableStream : public Stream
{
public:
	OteRef<Ote> m_array;
	Oop m_index;
	Oop m_readLimit;

	static constexpr size_t StreamArrayIndex = Stream::FixedSize;
	static constexpr size_t StreamIndexIndex = StreamArrayIndex + 1;
	static constexpr size_t StreamReadLimitIndex = StreamIndexIndex + 1;
	static constexpr size_t FixedSize = StreamReadLimitIndex + 1;
};

typedef TypedOte<PositionableStream> PosStreamOte;

class WriteStream : public PositionableStream
{
public:
	Oop m_writeLimit;

	static constexpr size_t StreamWriteLimitIndex = PositionableStream::FixedSize;
	static constexpr size_t FixedSize = StreamWriteLimitIndex + 1;
};
} // namespace St
