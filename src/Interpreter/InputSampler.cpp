// InputSampler.cpp: the background timer that tells the interpreter when to look for input (InputSampler.h)

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "Interpreter.h"
#include "AsyncEvents.h"
#include "VirtualMachine.h"
#include "InputSampler.h"
#include "VmPointers.h"

#include <algorithm>

void CALLBACK InputSampler::SamplerProc( PVOID lpParam, BOOLEAN timerOrWaitFired )
{
	if( !timerOrWaitFired )
		return;
	InputSampler* sampler = static_cast<InputSampler*>( lpParam );
	if( InterlockedDecrement( &sampler->m_pollCounter ) == 0 )
		VirtualMachine::Current().Events().NotifyPending();
}

void InputSampler::Initialize()
{
	m_hTimer = NULL;
	m_pollInterval = -1;
	ResetPollCounter();

	// The kinds of message that count as input: the same as the image's
	m_queueStatusMask = QS_POSTMESSAGE | QS_TIMER | QS_PAINT | QS_HOTKEY | QS_SENDMESSAGE;
	if( IsWindows8OrGreater() )
		m_queueStatusMask |= QS_MOUSE | QS_KEY | QS_RAWINPUT | QS_TOUCH | QS_POINTER;
	else if( IsWindowsXPOrGreater() )
		m_queueStatusMask |= QS_MOUSE | QS_KEY | QS_RAWINPUT;
	else
		m_queueStatusMask |= QS_MOUSE | QS_KEY;
#ifdef _DEBUG
	m_ticksReset = 0;
#endif
}

bool InputSampler::SetTimer( SmallInteger interval )
{
	LONG newInterval = static_cast<LONG>( std::min<int64_t>( interval, LONG_MAX ) );

	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	if( newInterval == 0 )
		newInterval = m_pollInterval;
	else
		m_pollInterval = newInterval;

	BOOL bSuccess = TRUE;
	if( m_hTimer == NULL )
		bSuccess = ::CreateTimerQueueTimer( &m_hTimer, NULL, SamplerProc, this, m_pollInterval, m_pollInterval, WT_EXECUTEINTIMERTHREAD );
	else if( newInterval != m_pollInterval )
		bSuccess = ::ChangeTimerQueueTimer( NULL, m_hTimer, m_pollInterval, m_pollInterval );

	if( !bSuccess )
		return false;

#ifdef _DEBUG
	m_ticksReset = timeGetTime();
#endif

	return true;
}

void InputSampler::CancelTimer()
{
	assert( ::GetCurrentThreadId() == Interpreter::MainThreadId() );

	if( m_hTimer != NULL ) {
		::DeleteTimerQueueTimer( NULL, m_hTimer, INVALID_HANDLE_VALUE );
		m_hTimer = NULL;
	}
}

void InputSampler::Terminate()
{
	CancelTimer();
}

void InputSampler::ResetPollCounter()
{
	InterlockedExchange( &m_pollCounter, 2 );
}

void InputSampler::CountSteps( SmallInteger steps )
{
	CancelTimer();
	m_pollCounter = -static_cast<LONG>( steps );
}

bool InputSampler::CountStep()
{
	return ++m_pollCounter >= 0;
}

bool InputSampler::PollInput()
{
	// Prevent further sampling by resetting the poll counter
	ResetPollCounter();

	if( m_pollInterval > 0 ) {
		// Look for any input in the queue, not just for new stuff
		if( ( ( ::GetQueueStatus( m_queueStatusMask ) >> 16 ) & m_queueStatusMask ) == 0 ) {
			// No input found, reset for next sampling
			ResetPollCounter();
		} else {
			// Note that we must signal the semaphore here because, even though
			// we signal the wakeup event allowing the idle task to restart, the
			// idler is running at a lower priority so if any background task is
			// running at full tilt it will prevent the idler from signalling
			// the input semaphore itself.
			VirtualMachine::Current().Events().Signal( Pointers.InputSemaphore );
			// By setting a Win32 event we guarantee that the image will continue
			// even if about to make a call to MsgWaitForMultipleObjects(), if we
			// don't do this then there is a possible window of opportunity where
			// the UI process will find the queue empty and go to sleep, after which
			// a message arrives, in the meantime input sampling occurs and GetQueueStatus
			// is called above clearing the "new message" flag that Windows holds.
			// Since MsgWaitForMultipleObjects() only returns when a "new" message
			// arrives, and the call to GetQueueStatus() has made sure that the queue
			// is marked as holding no new messages, this could allow the idle process
			// to send the image into an undesired sleep with the input semaphore signalled.
			// It is very unlikely, but it is possible, and Bill has found that it can
			// happen when using Sockets.
			VirtualMachine::Current().Events().SetWakeupEvent();
			return IsUserBreakRequested();
		}
	}

	return false;
}

bool InputSampler::IsUserBreakRequested()
{
	// Note that we want to call GetAsyncKeyState for each key to clear the state
	// so we don't want to early out just because one of the required keys has not
	// been pressed.

	const int hotkey = static_cast<int>( IntegerValueOf( Pointers.InterruptHotKey ) );
	int vk = hotkey & 0x1FF;
	bool interrupt = ( ::GetAsyncKeyState( vk ) & 0x8001 ) != 0;
	int modifiers = ( hotkey >> 9 );
	if( modifiers & FSHIFT )
		interrupt &= ( ::GetAsyncKeyState( VK_SHIFT ) & 0x8001 ) != 0;
	if( modifiers & FCONTROL )
		interrupt &= ( ::GetAsyncKeyState( VK_CONTROL ) & 0x8001 ) != 0;
	if( modifiers & FALT )
		interrupt &= ( ::GetAsyncKeyState( VK_MENU ) & 0x8001 ) != 0;
	return interrupt;
}

LONG InputSampler::Interval() const
{
	return m_pollInterval;
}

bool InputSampler::IsPollDue() const
{
	return m_pollCounter <= 0;
}
