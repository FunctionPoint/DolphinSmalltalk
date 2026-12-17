/******************************************************************************

	File: StByteArray.cpp

	Description:

	The implementation of class ByteArray (StByteArray.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "StByteArray.h"

using namespace St;

ByteArrayOte* ByteArray::New( size_t size )
{
	return reinterpret_cast<ByteArrayOte*>(
		ObjectMemory::NewByteObject<false, true>( Pointers.ClassByteArray, size ) );
}

ByteArrayOte* ByteArray::New( size_t size, const void* pBytes )
{
	return reinterpret_cast<ByteArrayOte*>(
		ObjectMemory::NewByteObject( Pointers.ClassByteArray, size, pBytes ) );
}

ByteArrayOte* ByteArray::NewWithRef( size_t size, const void* pBytes )
{
	ByteArrayOte* byteArray = New( size, pBytes );
	byteArray->m_count = 1;
	return byteArray;
}
