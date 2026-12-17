// VmInterrupts.cpp: the interrupts the VM sends to a Smalltalk process
// (VmInterrupts.h)

#include "pch.h"
#include "Ist.h"

#include "Interpreter.h"
#include "AsyncEvents.h"
#include "VirtualMachine.h"
#include "VmInterrupts.h"

void VmInterrupts::Queue( VmInterrupt interrupt, Oop arg )
{
	VirtualMachine::Current().Events().QueueInterrupt( Interpreter::ActualActiveProcessPointer(), interrupt, arg );
}

#ifdef _DEBUG
const char* VmInterrupts::Name( VmInterrupt interrupt )
{
	static const char* const names[] = {
		nullptr,
		"Terminate",
		"StackOverflow",
		"Breakpoint",
		"SingleStep",
		"AccessViolation",
		"IdlePanic",
		"Generic",
		"Started",
		"Kill",
		"FpFault",
		"UserInterrupt",
		"ZeroDivide",
		"OtOverflow",
		"ConstWrite",
		"Exception",
		"FpStack",
		"NoMemory",
		"HospiceCrisis",
		"BereavedCrisis",
		"CrtFault" };
	static_assert( std::size( names ) == IntegerValueOf( static_cast<Oop>( VmInterrupt::CrtFault ) ) + 1 );

	// The image may queue any number (Process>>queueInterrupt:with:)
	SmallInteger index = IntegerValueOf( static_cast<Oop>( interrupt ) );
	return index > 0 && index < static_cast<SmallInteger>( std::size( names ) ) ? names[ index ] : "(unknown)";
}
#endif
