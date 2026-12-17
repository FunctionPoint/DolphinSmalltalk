#pragma once

// VirtualMemoryStats.h: the memory that Windows can commit, and how much of it
// was in use, by all processes, when the object was created
// (VirtualMemoryStats.cpp), in bytes or megabytes

#include "Ist.h"

class VirtualMemoryStats
{
public:
	VirtualMemoryStats();

	size_t Total() const;
	size_t TotalMb() const;
	size_t Used() const;
	size_t UsedMb() const;

	// How much more the process can allocate. The address space is far bigger
	// than the memory, so this is what Windows can still commit: what is left of
	// the physical memory and the page file together.
	size_t Free() const;
	size_t FreeMb() const;

private:
	MEMORYSTATUSEX m_memStats;
};
