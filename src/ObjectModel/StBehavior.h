#pragma once

/******************************************************************************

	File: StBehavior.h

	Description:

	VM representation of Smalltalk Behavior classes. These are fundamental
	to the VM's execution machinery.

	N.B. The classes here defined are well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StObject.h"

union InstanceSpecification {
	struct
	{
		uint16_t isInt : 1;		// MUST be 1 (to avoid treatment as object)
		uint16_t fixedFields : 8; // Number of instance variables (must be zero for byte objects)
		uint16_t unusedSpecBits : 1;
		uint16_t nonInstantiable : 1; // The Behavior should not be instantiated, e.g. it is abstract
		uint16_t mourner : 1;			// Notify weak instances of the receiver when they suffer bereavements
		uint16_t indirect : 1;		// Byte object containing address of another object/external structure?
		uint16_t indexable : 1;		// variable or variableByte subclass?
		uint16_t pointers : 1;		// Pointers or bytes?
		uint16_t nullTerminated : 1;	// Null terminated byte object?

		union {
			uint16_t extraSpec : 16; // High word for class specific purposes (e.g. structure byte size)
			struct
			{
				St::StringEncoding encoding : 2;
				uint8_t : 6;
				uint8_t : 8;
			};
		};
	};
	SmallUinteger value;

	enum {
		NonInstantiableMask = 1 << 10,
		MournerMask = 1 << 11,
		IndirectMask = 1 << 12,
		IndexableMask = 1 << 13,
		PointersMask = 1 << 14,
		NullTermMask = 1 << 15,
		FixedFieldsMask = 0xFF << 1
	};
};

namespace St {
typedef uint8_t instvarcount_t;

class Behavior //: public Object
{
public:
	OteRef<BehaviorOte> m_superclass;
	OteRef<MethodDictOte> m_methodDictionary;
	InstanceSpecification m_instanceSpec;
	OteRef<ArrayOte> m_subclasses;

	static constexpr size_t SuperclassIndex = Object::FixedSize;
	static constexpr size_t MethodDictionaryIndex = SuperclassIndex + 1;
	static constexpr size_t InstanceSpecificationIndex = MethodDictionaryIndex + 1;
	static constexpr size_t SubClassesIndex = InstanceSpecificationIndex + 1;
	static constexpr size_t FixedSize = SubClassesIndex + 1;

	instvarcount_t FixedFields() const;
	BOOL IsPointers() const;
	BOOL IsBytes() const;
	BOOL IsIndexable() const;
	BOOL IsMourner() const;
	uint16_t ExtraSpec() const;
	BOOL IsIndirect() const;
};
} // namespace St
