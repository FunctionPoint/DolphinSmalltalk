/******************************************************************************

	File: StClassDescription.cpp

	Description:

	The implementation of classes Class and StringClass
	(StClassDescription.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "StString.h"
#include "StClassDescription.h"

using namespace St;

#ifdef _DEBUG
LPCSTR Class::Name() const
{
	return m_name->m_location->m_characters;
}
#endif

StringEncoding StringClass::Encoding() const
{
	return m_instanceSpec.encoding;
}
