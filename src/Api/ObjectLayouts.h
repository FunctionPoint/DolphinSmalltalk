#pragma once

/******************************************************************************
	File: ObjectLayouts.h
	Description:
	The compiler's view of Smalltalk objects: the layouts of the objects it reads and builds (classes, methods,
	blocks, variable bindings), and helpers for object bodies. The VM has its own, richer
	definitions of the same objects (ObjectModel\St*.h); these are kept apart so that the compiler doesn't depend
	on the VM's internal headers.

	Please do not rely on the internal representation the inline helpers expose: it may change.
******************************************************************************/

#include "OteRef.h"
#include "SmallIntegers.h"
#include "StMethodHeader.h"
#include "StBlockInfo.h"

#include <stdint.h>

// The address of an object table entry, which the compiler doesn't look into.
// The VM's own type for it is Ote* (Ote.h).
typedef void* ObjectPtr;
template <>
inline constexpr bool IsTableEntry<void> = true;
// An object table entry held in an object
typedef OteRef<void> ObjectRef;

///////////////////////////////////////////////////////////////////////////////
// Object layouts

typedef struct StVarByteObject {
	uint8_t fields[ 1 ];
} StVariantByteObject;

typedef struct StVarCharObject {
	unsigned char characters[ 1 ];
} StVarCharObject;

// Useful for accessing an object by index
typedef struct StVarObject {
	Oop fields[ 1 ];
} StVarObject;

typedef struct StVariableBinding {
	Oop key;
	Oop value;
} StVariableBinding;

typedef struct alignas( Oop ) StInstSpec {
	uint16_t isInt : 1;			 // MUST be 1 (to avoid treatment as object)
	uint16_t fixedFields : 8;	 // Number of instance variables (must be zero for byte objects)
	uint16_t unusedSpecBits : 2; // 2 free bits for other nice things
	uint16_t mourner : 1;		 // Notify weak instances of the receiver when they suffer bereavements
	uint16_t indirect : 1;		 // Byte object containing address of another object/external structure?
	uint16_t indexable : 1;		 // variable or variableByte subclass?
	uint16_t pointers : 1;		 // Pointers or bytes?
	uint16_t nullTerminated : 1; // Null terminated byte object?

	uint16_t extraSpec; // High word for class specific purposes (e.g. structure byte size, string encoding)
} StInstSpec;

typedef struct StBehavior {
	ObjectRef superclass;
	ObjectRef methodDictionary;
	StInstSpec instSpec;
	ObjectRef subclasses;
} StBehavior;

typedef struct StClassDescription {
	StBehavior behavior;
	ObjectRef instanceVariables;
	ObjectRef methodsCatalogue;
	ObjectRef protocols;
} StClassDescription;

typedef struct StClass {
	StClassDescription classdesc;
	ObjectRef name;
	ObjectRef classPool;
	ObjectRef sharedPools;
	ObjectRef comment;
	ObjectRef classCategories;
	ObjectRef guid;
} StClass;

typedef struct StMetaclass {
	StClassDescription classdesc;
	ObjectRef instanceClass;
} StMetaclass;

typedef struct StCompiledMethod {
	StMethodHeader header; // Must look like a small integer
	ObjectRef methodClass;
	ObjectRef selector;
	Oop srcRef;
	Oop byteCodes; // ByteArray of byte codes
	Oop aLiterals[ 1 ];
} StCompiledMethod;

typedef struct StBlockClosure {
	ObjectRef outer;
	ObjectRef method;
	Oop initialIp;
	BlockInfo infoFlags;
	Oop receiver;
	Oop copiedValues[ 1 ];
} StBlockClosure;

///////////////////////////////////////////////////////////////////////////////
// Object bodies

// An object table entry, as far as the helpers below need it. VmApi.cpp checks
// it against the VM's own definition (Ote.h).
struct StObjectTableEntry {
	static constexpr uint64_t SizeMask = UINT32_MAX; // The upper half holds the immutability flag
	static constexpr uint8_t PointersFlag = 0x02;
	static constexpr uint8_t NullTerminatedFlag = 0x10; // In a byte object

	StVarObject* location;
	Oop oteClass;
	uint64_t size; // In bytes, and the immutability flag
	uint8_t flags;
};

inline StVarObject* GetObj( ObjectPtr ote )
{
	return static_cast<const StObjectTableEntry*>( ote )->location;
}

inline uint8_t* FetchBytesOf( ObjectPtr ote )
{
	StVariantByteObject* pObj = (StVariantByteObject*) ( GetObj( ote ) );
	return pObj->fields;
}

inline size_t FetchByteLengthOf( ObjectPtr ote )
{
	return static_cast<const StObjectTableEntry*>( ote )->size & StObjectTableEntry::SizeMask;
}

inline size_t FetchWordLengthOf( ObjectPtr ote )
{
	return FetchByteLengthOf( ote ) / sizeof( Oop );
}

inline bool IsAString( const ObjectPtr ote )
{
	constexpr uint8_t Mask = StObjectTableEntry::PointersFlag | StObjectTableEntry::NullTerminatedFlag;
	return ( static_cast<const StObjectTableEntry*>( ote )->flags & Mask ) == StObjectTableEntry::NullTerminatedFlag;
}
