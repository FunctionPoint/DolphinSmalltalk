#pragma once

/******************************************************************************

	File: pch.h

	Description:

	The precompiled header of Dolphin.exe, included first by every C++ source of the VM and of the compiler (built by
	pch.cpp). It holds only what both use: the system and standard library headers, and the defines that must come
	before them. Nothing here may depend on whether the source is part of the VM or the compiler: the next header is the
	shared Environment.h, which the VM's sources include through Ist.h.

******************************************************************************/

#include "CompilerVersion.h"

// Enable templated overloads for secure version of old-style CRT functions that manipulate buffers but take no size arguments

#undef _CRT_SECURE_CPP_OVERLOAD_STANDARD_NAMES
#define _CRT_SECURE_CPP_OVERLOAD_STANDARD_NAMES 1
#undef _CRT_SECURE_CPP_OVERLOAD_SECURE_NAMES
#define _CRT_SECURE_CPP_OVERLOAD_SECURE_NAMES 1

// Prevent redefinition of QWORD type in <windns.h>
#define _WINDNS_INCLUDED_

// Prevent warning of redefinition of WIN32_LEAN_AND_MEAN in atldef.h
#define ATL_NO_LEAN_AND_MEAN

#define UMDF_USING_NTSTATUS

#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/timeb.h>
#include <float.h>
#include <io.h>
#include <fcntl.h>
#include <string.h>
#include <stddef.h>
#include <malloc.h>
#include <stdlib.h>
#include <locale.h>

#pragma warning( disable : 4711 ) // Function selected for automatic inline expansion
#pragma warning( disable : 4786 ) // Browser identifier truncated to 255 characters

#pragma warning( push, 3 )
// Disable warning about exception handling (we compile with exception handling disabled)
#pragma warning( disable : 4530 )
#include <ppl.h>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <streambuf>
#include <string>
#include <unordered_map>
#include <vector>
#pragma warning( pop )
#include <functional>
#include <cassert>
#include <mutex>

// Enable this to make a Debug build check the object memory at every step, which
// finds reference counting errors where they are made, but makes the VM about
// twice as slow:
// - The zero count table is reconciled whenever an object is added to it, not
//   only when it is full. An object that is used after its last reference has
//   gone from the stack is then freed at once, and the error shows every time.
// - The reference counts of all objects are checked before and after each
//   one-way become.
// It is only for Debug builds (_DEBUG): enable it after changing primitives or
// code that handles memory or reference counts, and rebuild.
// #define DEBUG_CHECK_MEMORY
#if defined( DEBUG_CHECK_MEMORY ) && !defined( _DEBUG )
#error DEBUG_CHECK_MEMORY needs a Debug build
#endif

// VERIFY( e ) is assert( e ), except that a Release build still evaluates e (for calls whose result is only checked)
#ifdef _DEBUG
#define VERIFY( e ) assert( e )
#else
#define VERIFY( e ) ( (void) ( e ) )
#endif

typedef _Return_type_success_( return >= 0 ) int32_t NTSTATUS;
#define NTSTATUS_DEFINED
#define _NTDEF_

// Windows
#pragma warning( push, 3 )

// Modify the following defines if you have to target a platform prior to the ones specified below.
// Refer to MSDN for the latest info on corresponding values for different platforms.
#define WINVER 0x0A00 // Allow use of features specific to Windows 10 and later. This does not mean the VM will only run on Windows 10.
#define _WIN32_WINNT WINVER
#define _WIN32_WINDOWS WINVER
#define _WIN32_IE 0x0500 // Target IE 5.0 or later.

// Define some things for ATL, in case there is any in this project

#define _ATL_CSTRING_EXPLICIT_CONSTRUCTORS // some CString constructors will be explicit

// turns off ATL's hiding of some common and often safely ignored warning messages
#define _ATL_ALL_WARNINGS

#include <windows.h>
#include <winver.h>
#include <mmsystem.h>

#pragma warning( pop )

#include <unknwn.h>

#pragma warning( push, 3 )
#include <icu.h>
#include <intrin.h>
#include <math.h>
#include <limits.h>
#include <fpieee.h>
#include <stdarg.h>
#include <setjmp.h>
#include <process.h>
#include <wtypes.h>
#include <winbase.h>
#include <winreg.h>
#include <winerror.h>
#include <CommCtrl.h>
#include <Strsafe.h>
#include <VersionHelpers.h>
#include <oaidl.h>
#include <ntstatus.h>
#pragma warning( pop )

#include <crtdbg.h>
