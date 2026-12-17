#pragma once

// ProcessPrimitives.h: the primitives of processes, semaphores and the
// scheduler (ProcessPrimitives.cpp). ProcessScheduler decides which process runs
// and the interpreter switches to it (Interpreter::CheckProcessSwitch), so a
// primitive that may switch answers the interpreter's stack pointer, which is
// then the new process's.

#include "Primitive.h"

class ProcessPrimitives
{
public:
	// ProcessorScheduler>>#yield (let other processes of the active process's
	// priority run)
	static Oop* YieldActive( Oop* const sp, primargcount_t argCount );

	// Semaphore>>#signal
	static Oop* Signal( Oop* const sp, primargcount_t argCount );

	// Semaphore>>#primSetSignals: (set the number of excess signals, after
	// resuming as many waiting processes as it allows)
	static Oop* SetSignals( Oop* const sp, primargcount_t argCount );

	// Semaphore>>#wait:ret: (the timeout must be 0 or INFINITE; the result goes
	// into the first field of the second argument)
	static Oop* Wait( Oop* const sp, primargcount_t argCount );

	// Process>>#resume, #resume: (the argument is the list to put it back on)
	static Oop* Resume( Oop* const sp, primargcount_t argCount );

	// Process>>#suspend
	static Oop* Suspend( Oop* const sp, primargcount_t argCount );

	// Process>>#primTerminate
	static Oop* Terminate( Oop* const sp, primargcount_t argCount );

	// Process>>#priority: (answers the old priority)
	static Oop* SetPriority( Oop* const sp, primargcount_t argCount );

	// Process>>#primStep: (run the process for a number of steps, then break)
	static Oop* SingleStep( Oop* const sp, primargcount_t argCount );

	// ProcessorScheduler>>#enableAsyncEvents: (answers whether they were
	// enabled before)
	static Oop* EnableInterrupts( Oop* const sp, primargcount_t argCount );

	// Process>>#queueInterrupt:with:
	static Oop* QueueInterrupt( Oop* const sp, primargcount_t argCount );

	// ProcessorScheduler>>#primUnwindInterrupt (end the active process's
	// overlapped call, if it has one)
	static Oop* UnwindInterrupt( Oop* const sp, primargcount_t argCount );

	// Process>>#at:put:, #basicAt:put: (store into the process's stack)
	static Oop* StackAtPut( Oop* const sp, primargcount_t argCount );
};
