/******************************************************************************

	File: ConstantSpace.cpp

	Description:

	The constant space (class ConstantSpace, ConstantSpace.h): as many whole
	pages as it needs. It starts with the VM's pointers
	to its special objects (_Pointers), followed by the constant objects (the
	empty object, the delimiter string and the 256 Character objects), which the
	ImageLoader fills in from the image. MakeReadOnly protects the pages once the
	image is loaded, so they must be page aligned and hold nothing else: it has
	its own PE section, VM.

	The linker merges sections with the same name before the '$' into one, in
	the order of the names after it. So _Pointers (VM$CNST1) comes first, then
	the empty object (VM$CNST2, right after them, where the loader puts it), then
	the rest of the space (VM$CNST3).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ConstantSpace.h"
#include "ObjectTable.h"
// These declare VmPointers (VmPointers.h can't be included on its own)
#include "ObjectMemory.h"
#include "Interpreter.h"

// Smalltalk classes
#include "StCharacter.h"

using namespace St;

namespace {
constexpr size_t ConstantObjectsSize = sizeof( VmPointers )
									   + ( ObjectTable::FirstCharacterIdx - ObjectTable::FirstBuiltInIdx ) * ObjectByteSize
									   + 2 * sizeof( Oop ) // The strings, rounded up
									   + ObjectTable::NumCharacters * sizeof( Character );
constexpr size_t ConstantSpaceSize = ( ConstantObjectsSize + ObjectMemory::PageSize - 1 ) / ObjectMemory::PageSize * ObjectMemory::PageSize;
}

#pragma section( "VM$CNST1", read, write )
#pragma section( "VM$CNST2", read, write )
#pragma section( "VM$CNST3", read, write )

__declspec( allocate( "VM$CNST1" ) ) __declspec( align( 4096 ) ) VmPointers _Pointers;

// The empty object, which all empty objects share (including the empty String, actually 1 byte long for its null
// terminator); see ObjectHeap::AllocateSmall. It takes an Oop's size of the space. (The braces make this a definition:
// extern "C" before a single declaration without an initializer only declares it.)
extern "C" {
__declspec( allocate( "VM$CNST2" ) ) alignas( Oop ) Object emptyObj;
}

// The rest of the space, for the other constant objects (the delimiter string and the 256 Character objects). They're
// only reached through the object table, never by name, so the linker is told to keep the array (with /Gw it would
// otherwise drop it as unreferenced).
extern "C" __declspec( allocate( "VM$CNST3" ) ) alignas( Oop ) uint8_t _vmConstantObjects[ ConstantSpaceSize - sizeof( VmPointers ) - sizeof( Oop ) ] = {};
#pragma comment( linker, "/INCLUDE:_vmConstantObjects" )

static_assert( sizeof( VmPointers ) == 150 * sizeof( Oop ), "VmPointers must match the image's layout (150 Oops)" );

void ConstantSpace::MakeWritable()
{
	DWORD oldProtection;
	::VirtualProtect( &_Pointers, ConstantSpaceSize, PAGE_READWRITE, &oldProtection );
}

void ConstantSpace::MakeReadOnly()
{
	memcpy( const_cast<VmPointers*>( &Pointers ), &_Pointers, sizeof( Pointers ) );

	DWORD oldProtection;
	::VirtualProtect( &_Pointers, ConstantSpaceSize, PAGE_READONLY, &oldProtection );
}

bool ConstantSpace::Includes( const void* address )
{
	const uint8_t* const start = reinterpret_cast<const uint8_t*>( &_Pointers );
	return address >= start && address < start + ConstantSpaceSize;
}
