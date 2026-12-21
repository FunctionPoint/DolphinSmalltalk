#pragma once

// ConstantSpace.h: the constant space (ConstantSpace.cpp), the pages that hold
// the VM registry (_Pointers) and the constant objects. It is read-only except
// while the VM changes it, so that a write to a constant object is noticed. A
// static class.

class ConstantSpace
{
public:
	// Allow changes. Every call must be followed by one of MakeReadOnly.
	static void MakeWritable();

	// Protect the pages again, after copying the registry to Pointers, from which
	// the VM reads it
	static void MakeReadOnly();

	static bool Includes( const void* address );
};
