/******************************************************************************

	File: StBehavior.cpp

	Description:

	The implementation of class Behavior (StBehavior.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "StBehavior.h"

using namespace St;

instvarcount_t Behavior::FixedFields() const
{
	return ( m_instanceSpec.value >> 1 ) & UINT8_MAX;
}

BOOL Behavior::IsPointers() const
{
	return m_instanceSpec.pointers;
}

BOOL Behavior::IsBytes() const
{
	return !m_instanceSpec.pointers;
}

BOOL Behavior::IsIndexable() const
{
	return m_instanceSpec.indexable;
}

BOOL Behavior::IsMourner() const
{
	return m_instanceSpec.mourner;
}

uint16_t Behavior::ExtraSpec() const
{
	return m_instanceSpec.extraSpec;
}

BOOL Behavior::IsIndirect() const
{
	return m_instanceSpec.indirect;
}
