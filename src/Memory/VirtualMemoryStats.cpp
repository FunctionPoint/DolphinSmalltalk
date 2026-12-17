// VirtualMemoryStats.cpp: the memory that Windows can commit
// (VirtualMemoryStats.h)

#include "pch.h"
#include "Ist.h"

#include "VirtualMemoryStats.h"

VirtualMemoryStats::VirtualMemoryStats()
{
	memset( &m_memStats, 0, sizeof( m_memStats ) );
	m_memStats.dwLength = sizeof( MEMORYSTATUSEX );
	::GlobalMemoryStatusEx( &m_memStats );
}

size_t VirtualMemoryStats::Total() const
{
	return static_cast<size_t>( m_memStats.ullTotalPageFile );
}

size_t VirtualMemoryStats::TotalMb() const
{
	return Total() / ( 1024 * 1024 );
}

size_t VirtualMemoryStats::Used() const
{
	return Total() - Free();
}

size_t VirtualMemoryStats::UsedMb() const
{
	return Used() / ( 1024 * 1024 );
}

size_t VirtualMemoryStats::Free() const
{
	return static_cast<size_t>( m_memStats.ullAvailPageFile );
}

size_t VirtualMemoryStats::FreeMb() const
{
	return Free() / ( 1024 * 1024 );
}
