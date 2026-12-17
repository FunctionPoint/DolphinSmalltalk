/******************************************************************************

	File: StBlockClosure.cpp

	Description:

	The implementation of class BlockClosure (StBlockClosure.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "StBlockClosure.h"

using namespace St;

SmallUinteger BlockClosure::InitialIp() const
{
	return IntegerValueOf( m_initialIp );
}

size_t BlockClosure::CopiedValuesCount( BlockOte* myOte ) const
{
	return myOte->PointersSize() - FixedSize;
}

stacktempcount_t BlockClosure::StackTempsCount() const
{
	return m_info.stackTempsCount;
}

envtempcount_t BlockClosure::EnvTempsCount() const
{
	return m_info.envTempsCount;
}

methodargcount_t BlockClosure::ArgumentCount() const
{
	return m_info.argumentCount;
}

bool BlockClosure::IsClean( BlockOte* ote ) const
{
	return m_receiver == Oop( Pointers.Nil ) && m_outer == Pointers.Nil && CopiedValuesCount( ote ) == 0 && EnvTempsCount() == 0;
}
