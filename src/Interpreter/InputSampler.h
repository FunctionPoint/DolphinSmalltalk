#pragma once

// InputSampler.h: the background timer that tells the interpreter when to look for input in the message queue
// (InputSampler.cpp), and the poll itself. Each tick counts down the poll counter, and when that reaches zero it flags
// an async event, so that the interpreter polls (PollInput, through Interpreter::SampleInput) at its next check.
// While the debugger steps, the counter holds the number of steps left instead (negative), and the timer is off.
// Part of VirtualMachine, which owns it (VirtualMachine::Current().Sampler()).

class InputSampler
{
public:
	InputSampler() = default;
	InputSampler( const InputSampler& ) = delete;
	InputSampler& operator=( const InputSampler& ) = delete;

	void Initialize();
	void Terminate();

	// Start the periodic timer at newInterval milliseconds (or, if 0, at the current interval), or change its interval.
	// Answers false (with the Windows error in GetLastError) if the timer can't be set.
	bool SetTimer( SmallInteger newInterval );
	void CancelTimer();

	// Start the count down again. It starts at 2, because the timer must fire twice before the count down is
	// considered to have expired: the timer fires periodically, and at least one whole interval should elapse. (A
	// periodic timer avoids the cost of resetting it each time input is processed.)
	void ResetPollCounter();

	// Look for input in the message queue, and start the count down again. If
	// there is input, signal the input semaphore and set the wakeup event, and
	// answer whether the user has pressed the interrupt hot key.
	bool PollInput();

	// Whether the user has pressed the interrupt hot key (exported to the image
	// as IsUserBreakRequested). Clears the keys' pressed state.
	static bool IsUserBreakRequested();

	// For the debugger: switch the timer off, and count down the given number of steps instead
	void CountSteps( SmallInteger steps );

	// Count one step; answers whether that was the last
	bool CountStep();

	// The sampling interval in milliseconds (0 or negative: not sampling)
	LONG Interval() const;

	// Whether the count down has expired (or, while stepping, whether steps are being counted)
	bool IsPollDue() const;

private:
	// The timer's callback, on a thread of the timer queue. lpParam is the InputSampler.
	static void CALLBACK SamplerProc( PVOID lpParam, BOOLEAN timerOrWaitFired );

	HANDLE m_hTimer = NULL;
	LONG m_pollInterval = -1;		 // Poll counter reset to this after each message queue poll
	volatile LONG m_pollCounter = 2; // When this goes to zero, it's time to poll for input
	DWORD m_queueStatusMask = 0;	 // The kinds of message that count as input (GetQueueStatus' flags)
#ifdef _DEBUG
	DWORD m_ticksReset = 0;
#endif
};
