#pragma once

// VmInterrupts.h: the interrupts the VM sends to a Smalltalk process
// (VmInterrupts.cpp). An interrupt is a number, which the image's
// ProcessorScheduler maps to the selector it performs (InterruptSelectors),
// with an argument. The VM queues an interrupt for the interpreter to deliver
// at its next check of the async events, or sends it at once
// (Interpreter::SendVmInterrupt).

// The interrupt numbers, as SmallInteger Oops
enum class VmInterrupt : SmallInteger {
	Terminate = IntegerObjectOf( 1 ),
	StackOverflow = IntegerObjectOf( 2 ),
	Breakpoint = IntegerObjectOf( 3 ),
	SingleStep = IntegerObjectOf( 4 ),
	AccessViolation = IntegerObjectOf( 5 ),
	IdlePanic = IntegerObjectOf( 6 ),
	Generic = IntegerObjectOf( 7 ),
	Started = IntegerObjectOf( 8 ),
	Kill = IntegerObjectOf( 9 ),
	FpFault = IntegerObjectOf( 10 ),
	UserInterrupt = IntegerObjectOf( 11 ),
	ZeroDivide = IntegerObjectOf( 12 ),
	OtOverflow = IntegerObjectOf( 13 ),
	ConstWrite = IntegerObjectOf( 14 ),
	// Miscellaneous exceptions
	Exception = IntegerObjectOf( 15 ),
	FpStack = IntegerObjectOf( 16 ),
	NoMemory = IntegerObjectOf( 17 ),
	HospiceCrisis = IntegerObjectOf( 18 ),
	BereavedCrisis = IntegerObjectOf( 19 ),
	CrtFault = IntegerObjectOf( 20 )
};

class VmInterrupts
{
public:
	// Queue interrupt, with arg, for the active process. The interpreter sends
	// it at its next check of the async events.
	static void Queue( VmInterrupt interrupt, Oop arg );

#ifdef _DEBUG
	// The interrupt's name, for traces
	static const char* Name( VmInterrupt interrupt );
#endif
};
