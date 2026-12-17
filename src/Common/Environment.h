#pragma once

/******************************************************************************

	File: Environment.h

	Description:

	The common definitions of Dolphin.exe, included by every C++ source of
	the VM (through Ist.h) and of the compiler, right after the precompiled
	header pch.h. Nothing here may depend on the VM's headers, which the
	compiler doesn't see. The Windows headers and the version defines they
	need are in pch.h.

******************************************************************************/

#include "TraceStream.h"

// The VM's diagnostic log. What is written to it goes to the debugger
// output (OutputDebugString).
tracestream& Trace();

// Write a message straight to the debugger output (Diagnostics.cpp): the
// first formatted like printf, the second the VM's string resource nPrompt
// formatted with its arguments like the VM's other messages (%1, %2, ...; see
// ErrorReport::Format). TRACE calls the first in the Debug VM only.
void TraceFormatted( const wchar_t* szFormat, ... );
void TraceFormatted( int nPrompt, ... );

#ifdef _DEBUG
#undef TRACE
#define TRACE ::TraceFormatted
#else
#define TRACE 1 ? ( (void) 0 ) : ::TraceFormatted
#endif

#include <crtdbg.h>

#define DEBUG_BREAK() __debugbreak()

#ifdef _DEBUG
#define ASSERT _ASSERTE
#else
#undef ASSERT
#define ASSERT( e ) ( (void) 0 )
#endif

// Allow nameless structs in unions (C4201, a widely supported extension),
// used by the object layouts (Ote.h, StMethod.h, ...) to read the same
// word as named bit fields or as a whole.
#pragma warning( disable : 4201 )
