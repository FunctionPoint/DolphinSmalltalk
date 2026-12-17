#pragma once

/******************************************************************************

	File: StMethod.h

	Description:

	VM representation of method related Smalltalk classes.

	N.B. The classes here defined are well known to the VM, and must not
	be modified in the image.

******************************************************************************/

#include "StObject.h"
#include "StBehavior.h"
#include "StMethodHeader.h"

// Turn off warning about zero length arrays
#pragma warning( disable : 4200 )

namespace St {
struct PackedBytecodes {
	union {
		struct {
			uint8_t first;
			uint8_t second;
			uint8_t third;
			uint8_t fourth;
		};
		uint32_t uintValue;
	};
};

class CompiledMethod : public Object
{
public:
	StMethodHeader m_header; // Must look like a small integer
	OteRef<BehaviorOte> m_methodClass;
	OteRef<SymbolOte> m_selector;
	Oop m_source;
	union {
		PackedBytecodes m_packedByteCodes;
		Oop m_byteCodes; // ByteArray of byte codes
	};
	Oop m_aLiterals[];

	static constexpr size_t HeaderIndex = Object::FixedSize;
	static constexpr size_t MethodClassIndex = HeaderIndex + 1;
	static constexpr size_t SelectorIndex = MethodClassIndex + 1;
	static constexpr size_t SourceIndex = SelectorIndex + 1;
	static constexpr size_t ByteCodesIndex = SourceIndex + 1;
	static constexpr size_t FixedSize = ByteCodesIndex + 1;

	static constexpr size_t LiteralStart = FixedSize;
};
} // namespace St
