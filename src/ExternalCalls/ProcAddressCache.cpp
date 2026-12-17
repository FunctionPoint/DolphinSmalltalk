// ProcAddressCache.cpp: class ProcAddressCache (ProcAddressCache.h), the
// addresses of the DLL functions that external call methods have looked up.

#include "pch.h"

#include "ProcAddressCache.h"
#include "ExternalCallFormat.h"

#include <mutex>
#include <unordered_map>
#include <vector>

namespace {
struct Entry {
	const ExtCall::ExternalMethodDescriptor* descriptor;
	FARPROC proc;
};

std::mutex cacheLock;

// The entries, and for each descriptor its entry's number, so that a
// descriptor whose number was cleared gets its old entry back
std::vector<Entry>& Entries()
{
	static std::vector<Entry> entries;
	return entries;
}

std::unordered_map<const ExtCall::ExternalMethodDescriptor*, uint32_t>& Numbers()
{
	static std::unordered_map<const ExtCall::ExternalMethodDescriptor*, uint32_t> numbers;
	return numbers;
}
} // namespace

FARPROC ProcAddressCache::Lookup( const ExtCall::ExternalMethodDescriptor* descriptor )
{
	uint32_t number = descriptor->proc;
	if( number == 0 )
		return nullptr;

	std::lock_guard lock( cacheLock );
	auto& entries = Entries();
	if( number > entries.size() )
		return nullptr;
	const Entry& entry = entries[ number - 1 ];
	return entry.descriptor == descriptor ? entry.proc : nullptr;
}

void ProcAddressCache::Add( ExtCall::ExternalMethodDescriptor* descriptor, FARPROC proc )
{
	std::lock_guard lock( cacheLock );
	auto& entries = Entries();
	auto& numbers = Numbers();
	auto found = numbers.find( descriptor );
	uint32_t number;
	if( found != numbers.end() ) {
		number = found->second;
		entries[ number - 1 ].proc = proc;
	}
	else {
		entries.push_back( { descriptor, proc } );
		number = static_cast<uint32_t>( entries.size() );
		numbers.emplace( descriptor, number );
	}
	descriptor->proc = number;
}
