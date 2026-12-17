#pragma once

/******************************************************************************

	File: CompilerVersion.h

	Description:

	The one place that checks the C++ compiler. Dolphin is built only with
	Visual Studio 2026 (platform toolset v145, MSVC 14.50 or later, which is
	_MSC_VER 1950 or later), so the sources need no checks for older compilers.
	Included first by the precompiled header (pch.h).

	It also checks the target: the VM is x64 only, so the sources need no
	checks for other architectures. The Smalltalk object memory keeps the
	32-bit layout of the image format (4-byte Oops), so code that stores an
	address in an object or object table entry converts it explicitly.

******************************************************************************/

#if !defined( _MSC_VER ) || _MSC_VER < 1950
#error Dolphin must be built with Visual Studio 2026 (toolset v145, MSVC 14.50 or later)
#endif

#ifndef _M_X64
#error The Dolphin VM is x64 only
#endif
