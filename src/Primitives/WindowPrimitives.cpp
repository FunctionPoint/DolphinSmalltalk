/******************************************************************************

	File: WindowPrimitives.cpp

	Description:

	The window primitives (class WindowPrimitives), which use WindowBridge.

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "WindowPrimitives.h"
#include "VirtualMachine.h"
#include "WindowBridge.h"

Oop* WindowPrimitives::HookWindowCreate( Oop* const sp, primargcount_t )
{
	_PrimitiveFailureCode failure = VirtualMachine::Current().Windows().HookWindowCreate( FromOop<Ote*>( *( sp - 1 ) ), *sp );
	return failure == _PrimitiveFailureCode::NoError ? sp - 1 : Primitive::Failure( failure );
}
