#pragma once

// VmTimer.h: the one-shot timer behind Smalltalk's Delays, which signals the TimingSemaphore when it fires, and the
// VM's microsecond clock (VmTimer.cpp). Only one timer is ever pending. The primitives that use them are in
// Primitives\TimerPrimitives.cpp. Part of VirtualMachine, which owns it (VirtualMachine::Current().Timer()).
//
// The timer is a multimedia timer, because these fire on a thread of their own rather than through the message loop,
// which is much closer to the Smalltalk timer concept, and they have a resolution down to 1 millisecond.

class VmTimer
{
public:
	VmTimer() = default;
	VmTimer( const VmTimer& ) = delete;
	VmTimer& operator=( const VmTimer& ) = delete;

	// Find the clock's frequency and the timer's longest period. Fails (and reports why) if there is no
	// high-resolution clock.
	bool Initialize();
	void Terminate();

	// Cancel the pending timer, if any. If it fires meanwhile, it does nothing.
	void Cancel();

	// Start the timer, to signal the TimingSemaphore after a delay in milliseconds (clamped to the longest period).
	// Any pending timer must have been cancelled. Answers 0, or the Windows error code if the timer can't be set.
	DWORD Start( SmallInteger milliseconds );

	// Microseconds since the system started, from the performance counter
	uint64_t MicrosecondClock() const;

private:
	// The timer's callback, on the multimedia timer's thread. dwUser is the VmTimer.
	static void CALLBACK TimeProc( UINT uId, UINT uMsg, DWORD_PTR dwUser, DWORD_PTR dw1, DWORD_PTR dw2 );

	uint64_t m_clockFrequency = 0;
	UINT m_maxPeriod = 0xFFFF;
	// The id of the pending timer, 0 if none, or -1 while one is being started. Changed by two threads.
	volatile LONG m_timerId = 0;
};
