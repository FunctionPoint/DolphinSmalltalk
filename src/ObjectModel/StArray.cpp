/******************************************************************************

	File: StArray.cpp

	Description:

	The implementation of class Array (StArray.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "StArray.h"

using namespace St;

ArrayOte* Array::New( size_t size )
{
	return reinterpret_cast<ArrayOte*>( ObjectMemory::NewPointerObject( Pointers.ClassArray, size ) );
}

ArrayOte* Array::NewUninitialized( size_t size )
{
	return reinterpret_cast<ArrayOte*>( ObjectMemory::NewUninitializedPointerObject( Pointers.ClassArray, size ) );
}
