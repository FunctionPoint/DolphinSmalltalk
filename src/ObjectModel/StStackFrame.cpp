/******************************************************************************

	File: StStackFrame.cpp

	Description:

	The implementation of class StackFrame (StStackFrame.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "StStackFrame.h"

using namespace St;

void StackFrame::SetInstructionPointer( SmallInteger nOffset )
{
	m_ip = IntegerObjectOf( nOffset );
}

BOOL StackFrame::IsBlockFrame() const
{
	return HasContext() ? FromOop<ContextOte*>( m_environment )->m_location->IsBlockContext() : FALSE;
}

BOOL StackFrame::HasContext() const
{
	return !IsIntegerObject( m_environment );
}
