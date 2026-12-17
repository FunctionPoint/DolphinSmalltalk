#pragma once

// TimerPrimitives.h: the clock and Delay timer primitives
// (TimerPrimitives.cpp), which use VmTimer.

#include "Primitive.h"

class TimerPrimitives
{
public:
	// The millisecond clock (MemoryManager>>#millisecondClock,
	// Delay class>>#millisecondClockValue, ...)
	static Oop* MillisecondClock( Oop* const sp, primargcount_t argCount );

	// The microsecond clock (Delay class>>#microsecondClockValue, ...)
	static Oop* MicrosecondClock( Oop* const sp, primargcount_t argCount );

	// Delay class>>#signalTimerAfter: (signal the TimingSemaphore after a
	// number of milliseconds; may switch processes)
	static Oop* SignalAtTick( Oop* const sp, primargcount_t argCount );
};
