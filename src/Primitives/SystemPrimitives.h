#pragma once

// SystemPrimitives.h: the primitives of the session and the VM as a whole:
// saving the image, quitting, the table of objects the VM knows, and the input poll
// (SystemPrimitives.cpp).

#include "Primitive.h"

class SystemPrimitives
{
public:
	// SessionManager>>#primSnapshot:backup:type:maxObjects: (save the image)
	static Oop* Snapshot( Oop* const sp, primargcount_t argCount );

	// SessionManager>>#primQuit: (end the process with the argument as its
	// exit code; doesn't return)
	static Oop* Quit( Oop* const sp, primargcount_t argCount );

	// VMLibrary>>#primRegistryAt:put: (store into the table of well-known
	// objects, VmPointers)
	static Oop* RegistryAtPut( Oop* const sp, primargcount_t argCount );

	// InputState>>#primSampleInterval: (set the interval at which the
	// interpreter polls for input, and answer the old one)
	static Oop* SampleInterval( Oop* const sp, primargcount_t argCount );
};
