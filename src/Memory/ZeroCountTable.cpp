/******************************************************************************

	File: ZeroCountTable.cpp

	Description:

	The Zero Count Table (class ZeroCountTable, ZeroCountTable.h), and the
	Interpreter members that count the references from the stack for it.

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ZeroCountTable.h"
#include "ObjectMemory.h"
#include "MemoryChecker.h"
#include "Interpreter.h"
#include "RcVm.h"

// Smalltalk classes
#include "StVirtualObject.h"
#include "ErrorReport.h"
#include "FatalExit.h"
#include "ObjectPrinter.h"

using namespace St;

Ote** ZeroCountTable::m_entries;
ptrdiff_t ZeroCountTable::m_entryCount;
ptrdiff_t ZeroCountTable::m_highWater;
bool ZeroCountTable::m_isReconciling;

#ifdef _DEBUG
size_t ZeroCountTable::m_deletedCount;
DWORD ZeroCountTable::m_lastReconcileTicks;

bool ZeroCountTable::Includes( Ote* ote )
{
	// Expensive serial search needed because we don't have a flag free in the OTE at present
	for( auto i = 0; i < m_entryCount; i++ )
		if( m_entries[ i ] == ote )
			return true;
	return false;
}
#endif

void ZeroCountTable::AddOop( Oop oop )
{
	if( !IsIntegerObject( oop ) )
		Add( FromOop<Ote*>( oop ) );
}

void ZeroCountTable::Add( Ote* ote )
{
	assert( m_entryCount >= 0 );

	// If we don't use a temp here, compiler generates code that needlessly reads the field from memory multiple times
	auto count = m_entryCount;
	m_entries[ count++ ] = ote;
	m_entryCount = count;

#ifndef DEBUG_CHECK_MEMORY
	if( count < m_highWater )
		return;
#endif

	Reconcile();
}

void ZeroCountTable::AddStackRef( Ote* ote )
{
	assert( m_entryCount >= 0 );

	// If we don't use a temp here, compiler generates code that needlessly reads the field from memory multiple times
	auto count = m_entryCount;
	m_entries[ count++ ] = ote;
	m_entryCount = count;

	if( count < m_highWater )
		return;

	// The Zct overflowed when attempting to repopulate it from the active process stack. We must "grow" it.
	Grow();
}

bool ZeroCountTable::IsReconciling()
{
	return m_isReconciling;
}

bool ZeroCountTable::Initialize()
{
	m_entryCount = 0;
	m_isReconciling = false;
	m_entries = static_cast<Ote**>( ::VirtualAlloc( NULL, ReserveSize * sizeof( Ote* ), MEM_RESERVE, PAGE_NOACCESS ) );
	if( !m_entries ) {
		ErrorReport::Report( IDP_ZCT_RESERVE_FAIL, ReserveSize, 0 );
		return false;
	}

	m_highWater = MinSize >> 1;
	Grow();

#ifdef _DEBUG
	m_lastReconcileTicks = timeGetTime();
#endif

	return true;
}

void ZeroCountTable::Grow()
{
	TRACE( L"ZCT overflow at %d entries (%d in use), growing to %d\n", m_highWater, m_entryCount, m_highWater * 2 );
	m_highWater <<= 1;
	// Reserve and high water must be powers of 2, so this should be unless about to overflow reserve
	assert( (DWORD) m_highWater <= ReserveSize );
	m_entries = static_cast<Ote**>( ::VirtualAlloc( m_entries, m_highWater * sizeof( Ote* ), MEM_COMMIT, PAGE_READWRITE ) );
	if( !m_entries )
		FatalExit::Raise( IDP_ZCT_COMMIT_FAIL, m_highWater, ReserveSize );
}

void ZeroCountTable::Shrink()
{
	TRACE( L"Shrink ZCT from %d entries (%d in use) to %d\n", m_highWater, m_entryCount, m_highWater / 2 );
	m_highWater >>= 1;

	// Can't shrink below one page
	if( m_highWater >= ( ObjectMemory::PageSize / sizeof( Ote* ) ) )
		::VirtualFree( m_entries + m_highWater, m_highWater * sizeof( Ote* ), MEM_DECOMMIT );
}

Oop* ZeroCountTable::Reconcile()
{
#ifdef _DEBUG
	DWORD dwTicksNow = timeGetTime();
	if( ExecutionTrace::Level() ) {
		tracelock lock( Trace() );
		Trace() << L"Reconciling Zct after " << std::dec << dwTicksNow - m_lastReconcileTicks << L" mS: ";
		// OtePools::DumpStats();
		Trace() << L"..." << std::endl;
	}
	m_lastReconcileTicks = timeGetTime();
	const auto oldCount = m_entryCount;
#endif

	Oop* const sp = Interpreter::m_registers.m_stackPointer;

	Empty( sp );
	Populate( sp );

#ifdef _DEBUG
	if( ExecutionTrace::Level() ) {
		DWORD dwTicksAfter = timeGetTime();
		TraceFormatted( L"Zct reconciled in %dmS: %d objects were deleted, %d slots free'd, %d still in use\n", dwTicksAfter - dwTicksNow, m_deletedCount, oldCount - m_entryCount, m_entryCount );
		// OtePools::DumpStats();
		if( m_entryCount > 0 )
			Dump();
	}
#endif

	return sp;
}

void ZeroCountTable::Empty( Oop* const sp )
{
	if( m_isReconciling )
		__debugbreak();
#ifdef _DEBUG
	m_deletedCount = 0;

	if( ExecutionTrace::Level() )
		Interpreter::CheckReferencesNoFix();
	else
		MemoryChecker::CheckStackReferences( sp );
#endif

	// Bump the refs from the stack. Any objects remaining in the ZCT with zero counts
	// are truly garbage.
	Interpreter::IncStackRefs( sp );

	Ote** entries = m_entries;
	// This tells us that we are in the process of reconcilation
	m_isReconciling = true;
	const auto oldCount = m_entryCount;
	m_entryCount = -1;

	for( auto i = 0; i < oldCount; i++ ) {
		Ote* ote = entries[ i ];
		if( !ote->IsFree() && ote->m_count == 0 ) {
			// Note that deallocate cannot make new Zct entries
			// Because we have bumped the ref. counts of all stack ref'd objects, only true
			// garbage objects can ever have a ref. count of zero. Therefore objects whose
			// counts drop to zero as this one is freed aren't added to the Zct, but freed
			// with it (FreeUnreferenced counts them down with DecRefs, not CountDown).
#ifdef _DEBUG
			m_deletedCount++;
#endif
			ObjectMemory::FreeUnreferenced( ote );
		}
	}

	//	Interpreter::CheckReferencesNoFix();
}

void Interpreter::IncStackRefs( Oop* const sp )
{
	Process* pProcess = ActualActiveProcess();
	// Before the first process exists there are no stack references
	if( pProcess == nullptr )
		return;
	for( Oop* pOop = pProcess->m_stack; pOop <= sp; pOop++ ) {
		if( !IsIntegerObject( *pOop ) ) {
			Ote* ote = FromOop<Ote*>( *pOop );
			ote->CountUp();
		}
	}
}

void Interpreter::DecStackRefs( Oop* const sp )
{
	Process* pProcess = ActualActiveProcess();
	// Before the first process exists there are no stack references
	if( pProcess == nullptr )
		return;
	for( Oop* pOop = pProcess->m_stack; pOop <= sp; pOop++ ) {
		if( !IsIntegerObject( *pOop ) ) {
			Ote* rootOte = FromOop<Ote*>( *pOop );
			rootOte->CountDownStackRef();
		}
	}
}

void ZeroCountTable::Populate( Oop* const sp )
{
	assert( m_entryCount <= 0 );

	// To build the new Zct all we need do is CountDown() everything in the current process
	// stack. Any counts that dropped to zero, will get put back in the new Zct.
	m_entryCount = 0;

	// This will populate the Zct with all objects ref'd only from the active process stack
	Interpreter::DecStackRefs( sp );

	if( m_entryCount > ( m_highWater - ( m_highWater >> 2 ) ) ) {
		// More than 75% full, then grow it
		Grow();
	} else if( ( m_highWater > (ptrdiff_t) MinSize ) && ( m_entryCount < ( m_highWater >> 2 ) ) ) {
		// Less than 25% full, so shrink it
		Shrink();
	}

	// Reconciliation complete
	m_isReconciling = false;
}

#ifdef _DEBUG
void ZeroCountTable::Dump()
{
	Trace() << L"===========================================================" << std::endl;
	Trace() << L"ZCT @ " << std::hex << m_entries << L", size: " << std::dec << m_entryCount << std::endl;
	Trace() << L"===========================================================" << std::endl;

	for( auto i = 0; i < m_entryCount; i++ )
		Trace() << std::dec << i << L": " << std::hex << (uintptr_t) m_entries[ i ] << L": " << m_entries[ i ] << std::endl;

	Trace() << L"===========================================================" << std::endl;
}
#endif
