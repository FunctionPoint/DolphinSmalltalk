/******************************************************************************

	File: InterpreterGarbageCollection.cpp

	Description:

	The Interpreter class's garbage collection methods

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "ObjectTable.h"
#include "GarbageCollector.h"
#include "Interpreter.h"
#include "AsyncEvents.h"
#include "FinalizationQueues.h"
#include "OverlappedCall.h"
#include "ProcessScheduler.h"
#include "VirtualMachine.h"
#include "WindowBridge.h"

using namespace St;

bool Interpreter::DisableAsyncGc( bool bDisable )
{
	if( bDisable == m_bAsyncGcDisabled )
		return bDisable;

	m_bAsyncGcDisabled = bDisable;
	if( !m_bAsyncGcDisabled ) {
		// If previously disabled, may be OT overflow interrupts pending that we should consolidate
		// into one
		if( m_nOtOverflows > 0 ) {
			m_nOtOverflows = 0;
#ifdef _DEBUG
			CheckReferences();
#endif
			VmInterrupts::Queue( VmInterrupt::OtOverflow, IntegerObjectOf( ObjectTable::Size() ) );
		}
		return true;
	} else
		return false;
}

void Interpreter::NotifyOtOverflow()
{
	if( m_bAsyncGcDisabled ) {
		m_nOtOverflows++;
	} else {
#ifdef _DEBUG
		CheckReferences();
#endif
		VmInterrupts::Queue( VmInterrupt::OtOverflow, IntegerObjectOf( ObjectTable::Size() ) );
	}
}

void Interpreter::SyncGc( uintptr_t gcFlags )
{
	AsyncGc( gcFlags );
	CheckProcessSwitch();
}

void Interpreter::AsyncGc( uintptr_t gcFlags )
{
	if( m_bAsyncGcDisabled ) {
		m_nOtOverflows++;
		return;
	}

	ResizeActiveProcess();

	GarbageCollector::Collect( gcFlags, m_registers.m_stackPointer );
}

void Interpreter::MarkRoots()
{
	ProcessScheduler::MarkRoots();
	VirtualMachine::Current().Windows().MarkRoots();
	OverlappedCall::MarkRoots();
}

// Update the Oops the VM holds after a compaction, from the forwarding pointers
// in the old object table entries
void Interpreter::OnCompact()
{
	// Reinitialize the various VM circular queues
	VirtualMachine::Current().Finalization().OnCompact();
	VirtualMachine::Current().Events().OnCompact();

	ProcessScheduler::OnCompact();
	VirtualMachine::Current().Windows().OnCompact();

	GarbageCollector::UpdateOop( m_oopMessageSelector );
	GarbageCollector::UpdateOop( m_registers.m_oopNewMethod );
	ASSERT( ObjectMemory::IsKindOf( m_registers.m_oopNewMethod, Pointers.ClassCompiledMethod ) );
	GarbageCollector::UpdateOop( m_registers.m_oteActiveProcess );
	ASSERT( ObjectMemory::IsKindOf( m_registers.m_oteActiveProcess, Pointers.ClassProcess ) );

	MethodCache::Flush();

	OverlappedCall::OnCompact();
}
