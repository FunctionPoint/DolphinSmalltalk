#pragma once

/******************************************************************************

	File: StMagnitude.h

	Description:

	VM representation of Smalltalk abstract magnitude classes.

	N.B. Some of the classes here defined are well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StObject.h"

namespace St {
class Magnitude : public Object
{
public:
	static constexpr size_t FixedSize = Object::FixedSize;
};

class ArithmeticValue : public Magnitude
{
};

class Number : public ArithmeticValue
{
};
} // namespace St
