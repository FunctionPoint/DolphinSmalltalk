/******************************************************************************

	File: CallbackPrimitives.cpp

	Description:

	The primitives that end a callback (class CallbackPrimitives), which use
	CallIn.

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "CallbackPrimitives.h"
#include "CallIn.h"
#include "VirtualMachine.h"

Oop* CallbackPrimitives::Return( Oop* const sp, primargcount_t )
{
	return VirtualMachine::Current().Calls().ReturnFromCallback( sp );
}

Oop* CallbackPrimitives::Unwind( Oop* const sp, primargcount_t )
{
	return VirtualMachine::Current().Calls().UnwindCallback( sp );
}
