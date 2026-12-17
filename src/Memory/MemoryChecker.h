#pragma once

// MemoryChecker.h: consistency checks of the object memory, in Debug builds only
// (MemoryChecker.cpp). Most callers need Interpreter::CheckReferences, which
// first sizes the active process. A static class.

#ifdef _DEBUG

#include "OteTypes.h"

class MemoryChecker
{
public:
	// Count the references to all objects again, and compare them with the
	// objects' reference counts, which are corrected. Writes the differences to
	// the trace stream, and asserts if a count was too small.
	static void CheckReferences();

	// Check that the objects without counted references on the active process's
	// stack, up to sp, are in the zero count table
	static void CheckStackReferences( Oop* const sp );

	// Check that the small objects are in the pools or the small-block heap
	static void CheckPools();

private:
	static void AddReferencesFrom( Ote* ote );

	static bool m_ignoreCountsTooLarge;
};

#endif
