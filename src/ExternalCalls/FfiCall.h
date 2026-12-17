#pragma once

/******************************************************************************

	File: FfiCall.h

	Description:

	Calling a function whose signature is only known at run time, through
	libffi (src\ThirdParty\libffi). Used by the external call primitives
	(ExternalCalls.cpp), which convert the Smalltalk arguments to these types
	first. On x64 Windows every function has the same calling convention, so
	the image's stdcall and cdecl declarations are called alike.

******************************************************************************/

#include <cstdint>

class FfiCall
{
public:
	// The types of the arguments and results, as libffi is told them
	enum class Type : uint8_t {
		Void,	 // Results only
		UInt32,	 // 32-bit integers, booleans and characters (smaller ones are widened)
		Pointer, // Pointers and handles
		UInt64,
		Float,
		Double,
		Struct, // A structure passed by value, of Arg::size bytes
	};

	struct Arg {
		Type type;
		uint32_t size;	   // The size of a Struct, in bytes; ignored for the other types
		const void* value; // Points at the value (for a Struct, at its bytes)
	};

	union Result {
		uint32_t u32;
		uintptr_t ptr;
		uint64_t u64;
		float f;
		double d;
	};


	// Call function with the arguments, and store its result (resultType must not be Struct). Answers false, without
	// calling the function, if libffi rejects the signature.
	static bool Call( void* function, Type resultType, const Arg* args, unsigned argCount, Result* result );
};
