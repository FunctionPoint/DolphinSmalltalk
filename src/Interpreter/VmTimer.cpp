// VmTimer.cpp: the one-shot timer behind Smalltalk's Delays, and the VM's microsecond clock (VmTimer.h)

#include "pch.h"
#include "Ist.h"

#pragma comment( lib, "winmm.lib" )

#include "ObjectMemory.h"
#include "Interpreter.h"
#include "AsyncEvents.h"
#include "VirtualMachine.h"
#include "RcVm.h" // For error message ids
#include "VmTimer.h"
#include "ErrorReport.h"

// N.B. This routine is called from a separate thread (in Win32), rather than in interrupt time, but careful coding is
// still important. The recommended list of routines is limited to:
//		EnterCriticalSection	ReleaseSemaphore
//		LeaveCriticalSection	SetEvent
//		timeGetSystemTime		timeGetTime
//		OutputDebugString		timeKillEvent
//		PostMessage				timeSetEvent
//
// "If a Win32 low-level audio callback [we are using mm timers here] shares data with other code, a Critical Section
// or similar mutual exclusion mechanism should be used to protect the integrity of the data". Access to the
// asynchronous semaphore array is protected by a critical section in AsyncEvents::Signal and Interpreter::CheckProcessSwitch
// routines. We don't really care that much about the timer id.
void CALLBACK VmTimer::TimeProc( UINT uId, UINT /*uMsg*/, DWORD_PTR dwUser, DWORD_PTR /*dw1*/, DWORD_PTR /*dw2*/ )
{
	VmTimer* timer = reinterpret_cast<VmTimer*>( dwUser );

	// Avoid firing a timer which has been cancelled (or is about to be cancelled!). Setting the id to 0 with an
	// interlocked exchange lets the main thread recognise that the timer has fired without race conditions.

	if( InterlockedExchange( &timer->m_timerId, 0 ) != 0 ) {
		// If not previously killed (which is very unlikely except in certain exceptional circumstances where the timer
		// is killed at the exact moment it is about to fire) then go ahead and signal the semaphore and the wakeup event

		// We mustn't access Pointers from an async thread when object memory is compacting, as the Pointer will be wrong
		VirtualMachine::Current().Events().Lock();

		SemaphoreOte* timerSemaphore = Pointers.TimingSemaphore;
		assert( !IsIntegerObject( timerSemaphore ) );
		assert( !timerSemaphore->IsFree() );
		assert( timerSemaphore->m_oteClass == Pointers.ClassSemaphore );

		// Signal the semaphore asynchronously, which will be detected in sync. with the dispatching of byte codes, and
		// properly signalled
		VirtualMachine::Current().Events().SignalUnlocked( timerSemaphore );
		// Signal the timing Event, in case the idle process has put the VM to sleep
		VirtualMachine::Current().Events().SetWakeupEvent();

		VirtualMachine::Current().Events().Unlock();
	} else
		// An old timer (which should have been cancelled) has fired
		TRACE( L"Old timer %d fired, current %d\n", uId, timer->m_timerId );
}

void VmTimer::Cancel()
{
	// To avoid any race conditions against the timer id (it is quite common for the timer to fire, for example,
	// before the timeSetEvent() call has actually returned if the duration is very short, because the timer thread is
	// operating at a very high priority), we use an interlocked operation. If the outstanding timer now fires, it will
	// do nothing. We'll end up killing something which is already dead of course, but that should be OK.
	UINT outstandingId = static_cast<UINT>( InterlockedExchange( &m_timerId, 0 ) );
	if( outstandingId ) {
		UINT kill = ::timeKillEvent( outstandingId );
		if( kill != TIMERR_NOERROR )
			TraceFormatted( L"Failed to kill timer %u (%d,%d)!\n\r", outstandingId, kill, GetLastError() );
	}
}

DWORD VmTimer::Start( SmallInteger milliseconds )
{
	// Clamp the requested delay to the maximum if it is too large. This simplifies the Delay code in the image a little.
	if( milliseconds > SmallInteger( m_maxPeriod ) )
		milliseconds = m_maxPeriod;

	// Set the timer id to a non-zero value just in case the timer fires before timeSetEvent() returns. This allows
	// TimeProc to recognise the timer as valid (it doesn't really care about the id anyway, just that we're interested
	// in it). N.B. We shouldn't need an interlocked operation here because, assuming no bugs in the Win32 MM timers,
	// we've killed any outstanding timer, and the timer thread should be dormant.
	InterlockedExchange( &m_timerId, -1 ); // -1 is not used as a timer ID.

	UINT newTimerId = ::timeSetEvent( static_cast<UINT>( milliseconds ), 0, TimeProc, reinterpret_cast<DWORD_PTR>( this ), TIME_ONESHOT );
	if( newTimerId && newTimerId != UINT( -1 ) ) {
		// Unless timer has already fired, record the timer id so can cancel if necessary
		InterlockedCompareExchange( &m_timerId, static_cast<LONG>( newTimerId ), -1 );
		return 0;
	}

	// System refused to set timer for some reason
	DWORD dwErr = GetLastError();
	TraceFormatted( L"Oh no, failed to set a timer for %lld mS (%d)!\n\r", milliseconds, dwErr );
	return dwErr;
}

uint64_t VmTimer::MicrosecondClock() const
{
	// QPC is declared as returning (via out param) a signed value, but this makes no sense because the function boils
	// down to a wrapper around the RDTSC instruction, which Intel's docs make clear provides an unsigned 64-bit
	// counter. Treating the value as unsigned allows for more efficient division operations, and of course we never
	// want a negative value for this counter (even if we'd have turned to stone long before).

	uint64_t counter;
	// Don't bother checking return value as according to the MSDN docs this won't fail on XP and later
	::QueryPerformanceCounter( reinterpret_cast<LARGE_INTEGER*>( &counter ) );

	uint64_t seconds = counter / m_clockFrequency;
	uint64_t remainder = counter % m_clockFrequency;
	uint64_t microsecs = seconds * 1000000 + ( remainder * 1000000 / m_clockFrequency );
	return microsecs;
}

bool VmTimer::Initialize()
{
	if( ::QueryPerformanceFrequency( reinterpret_cast<LARGE_INTEGER*>( &m_clockFrequency ) ) == 0 ) {
		// MSDN says this shouldn't happen: "On systems that run Windows XP or later, the function will always succeed and will thus never return zero."
		ErrorReport::ReportWin32( IDP_NO_HIRES_CLOCK, ::GetLastError() );
		return false;
	}

	m_timerId = 0;
	TIMECAPS tc;
	::timeGetDevCaps( &tc, sizeof( TIMECAPS ) );
	m_maxPeriod = tc.wPeriodMax;

	return true;
}

void VmTimer::Terminate()
{
	if( m_timerId != 0 ) {
		MMRESULT err = ::timeKillEvent( static_cast<UINT>( m_timerId ) );
		if( err != TIMERR_NOERROR )
			TraceFormatted( L"Shutdown Error %u calling %s(%u)\n", err, L"timeKillEvent", m_timerId );
	}
}
