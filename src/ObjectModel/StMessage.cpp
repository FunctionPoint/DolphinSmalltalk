/******************************************************************************

	File: StMessage.cpp

	Description:

	The implementation of class Message (StMessage.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "StMessage.h"

using namespace St;

MessageOte* Message::New()
{
	return reinterpret_cast<MessageOte*>(
		ObjectMemory::NewPointerObject( Pointers.ClassMessage, FixedSize ) );
}

MessageOte* Message::NewUninitialized()
{
	return reinterpret_cast<MessageOte*>(
		ObjectMemory::NewUninitializedPointerObject( Pointers.ClassMessage, FixedSize ) );
}
