// WindowBridge.cpp: the VM's message window, the window creation hook and the dialog procedure (WindowBridge.h)

#include "pch.h"
#include "Ist.h"

#include "RcVm.h"
#include "ObjectMemory.h"
#include "GarbageCollector.h"
#include "Interpreter.h"
#include "AsyncEvents.h"
#include "WindowBridge.h"
#include "VirtualMachine.h"
#include "CallIn.h"

#include "StExternal.h"
#include "ErrorReport.h"
#include "ObjectPrinter.h"

using namespace St;

#define VM_WND_CLASS L"_VMWnd"

///////////////////////////////////////////////////////////////////////////////
// The VM's window

LRESULT CALLBACK WindowBridge::VmWindowProc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam )
{
	switch( static_cast<VmMessage>( uMsg ) ) {
	case VmMessage::Sync:
		return CallIn::WndProc( hWnd, uMsg, wParam, lParam );
	case VmMessage::SyncCallback:
		return CallIn::GenericCallbackMain( static_cast<SmallInteger>( wParam ), reinterpret_cast<CallbackArgs*>( lParam ) );
	case VmMessage::SyncVirtual:
		return CallIn::VirtualCallbackMain( static_cast<SmallInteger>( wParam ), reinterpret_cast<CallbackArgs*>( lParam ) );
	default:
		return DefWindowProc( hWnd, uMsg, wParam, lParam );
	}
}

///////////////////////////////////////////////////////////////////////////////
// Subclassing windows as they are created, and the dialog procedure

void WindowBridge::SubclassWindow( Ote* window, HWND hWnd )
{
	ASSERT( !IsIntegerObject( window ) );
	// As this is called from an external entry point, we must ensure that OT/stack overflows
	// are handled, and also that we catch the SE_VMCALLBACKUNWIND exceptions
	__try {
		bool bDisabled = VirtualMachine::Current().Events().DisableInterrupts( true );
		Oop retVal = VirtualMachine::Current().Calls().PerformWith( ToOop( window ), Pointers.subclassWindowSymbol, ToOop( ExternalHandle::New( hWnd ) ) );
		ObjectMemory::CountDown( retVal );
		ASSERT( VirtualMachine::Current().Events().AreInterruptsDisabled() );
		VirtualMachine::Current().Events().DisableInterrupts( bDisabled );
	} __except( CallIn::CallbackExceptionFilter( GetExceptionInformation() ) ) {
		TraceFormatted( L"WARNING: Unwinding WindowBridge::SubclassWindow(%#x, %#x)\n", window, hWnd );
	}
}

LRESULT CALLBACK WindowBridge::CbtFilterHook( int code, WPARAM wParam, LPARAM lParam )
{
	WindowBridge& bridge = VirtualMachine::Current().Windows();

	// Looking for HCBT_CREATEWND, just pass others on...
	if( code == HCBT_CREATEWND ) {
		Ote* underConstruction = bridge.m_underConstruction;

		if( !underConstruction->IsNil() ) {
			// Nil this out as soon as possible
			bridge.m_underConstruction = Pointers.Nil;
			underConstruction->CountDown();

			ASSERT( wParam != NULL ); // should be non-NULL HWND

			// Pass to Smalltalk for subclassing (catch unwind failures so not thrown out)
			bridge.SubclassWindow( underConstruction, HWND( wParam ) );
		}
	}

	return ::CallNextHookEx( bridge.m_hHookOldCbtFilter, code, wParam, lParam );
}

_PrimitiveFailureCode WindowBridge::HookWindowCreate( Ote* window, Oop arg )
{
	Ote* underConstruction = m_underConstruction;

	if( !underConstruction->IsNil() && underConstruction != window ) {
		if( arg == ToOop( Pointers.Nil ) ) {
			tracelock lock( Trace() );
			Trace() << L"WARNING: Forcibly unhooking create for " << std::hex << underConstruction << std::endl;
			ObjectMemory::NilOutPointer( m_underConstruction );
		} else {
			// Hooked by another window - fail the primitive
			return _PrimitiveFailureCode::IllegalStateChange;
		}
	} else if( arg == Oop( Pointers.True ) ) {
		// Hooking
		if( underConstruction != window ) {
			ASSERT( underConstruction->IsNil() );
			m_underConstruction = window;
			window->CountUp();
		}
	} else if( arg == Oop( Pointers.False ) ) {
		// Unhooking
		if( underConstruction == window ) {
			tracelock lock( Trace() );
			Trace() << L"WARNING: Unhooking create for " << std::hex << underConstruction << L" before HCBT_CREATEWND" << std::endl;
			ObjectMemory::NilOutPointer( m_underConstruction );
		} else
			ASSERT( underConstruction->IsNil() );
	} else
		return _PrimitiveFailureCode::InvalidParameter1; // Invalid argument

	return _PrimitiveFailureCode::NoError;
}

LRESULT CALLBACK WindowBridge::DialogProc( HWND /*hWnd*/, UINT /*uMsg*/, WPARAM /*wParam*/, LPARAM /*lParam*/ )
{
	return FALSE;
}

///////////////////////////////////////////////////////////////////////////////
// The window under construction, a GC root

void WindowBridge::MarkRoots()
{
	GarbageCollector::MarkRoot( m_underConstruction );
}

void WindowBridge::OnCompact()
{
	GarbageCollector::UpdateOop( m_underConstruction );
}

void WindowBridge::ReincrementReferences()
{
	m_underConstruction->CountUp(); // Window currently under construction or nil
}

///////////////////////////////////////////////////////////////////////////////

bool WindowBridge::CreateVmWindow()
{
	WNDCLASSW wndClass;
	wndClass.style = 0;
	wndClass.lpfnWndProc = VmWindowProc;
	wndClass.cbClsExtra = 0;
	wndClass.cbWndExtra = 0;
	wndClass.hInstance = ModuleInfo::Containing( VmWindowProc );
	wndClass.hIcon = NULL;
	wndClass.hCursor = NULL;
	wndClass.hbrBackground = (HBRUSH) COLOR_WINDOW;
	wndClass.lpszMenuName = NULL;
	wndClass.lpszClassName = VM_WND_CLASS;
	m_vmWindowClass = RegisterClass( &wndClass );

	m_hWndVm = CreateWindowW( VM_WND_CLASS, L"", WS_CHILD, 0, 0, 0, 0, HWND_MESSAGE, NULL, wndClass.hInstance, NULL );
	if( m_hWndVm == NULL ) // early OSs did not support message-only windows
		m_hWndVm = CreateWindowW( VM_WND_CLASS, L"", 0, 0, 0, 0, 0, NULL, NULL, wndClass.hInstance, NULL );
	if( m_hWndVm == NULL ) {
		ErrorReport::ReportWin32( IDP_FAIL_TO_CREATE_VM_WND, ::GetLastError() );
		return false;
	}
	return true;
}

void WindowBridge::InitializeAfterLoad()
{
	m_underConstruction = Pointers.Nil;
}

bool WindowBridge::InstallCreateHook()
{
	// Before starting the Smalltalk, install the Windows CBT hook for catching window creates
	// Note that we don't bother installing and deinstalling this as we forward most messages
	// in double quick time (see CbtFilterHook), and also the MFC doesn't!
	m_hHookOldCbtFilter = ::SetWindowsHookEx( WH_CBT, CbtFilterHook, NULL, ::GetCurrentThreadId() );
	if( m_hHookOldCbtFilter == NULL ) {
		ErrorReport::Report( IDP_FAIL_TO_HOOK, ::GetLastError() );
		return false;
	}

	return true;
}

void WindowBridge::RemoveCreateHook()
{
	if( m_hHookOldCbtFilter != NULL )
		VERIFY( ::UnhookWindowsHookEx( m_hHookOldCbtFilter ) );
	m_hHookOldCbtFilter = NULL;
}

void WindowBridge::DestroyVmWindow()
{
	if( m_hWndVm ) {
		DestroyWindow( m_hWndVm );
		m_hWndVm = NULL;
	}
	if( m_vmWindowClass ) {
		UnregisterClass( VM_WND_CLASS, ModuleInfo::Containing( VmWindowProc ) );
		m_vmWindowClass = NULL;
	}
}

HWND WindowBridge::VmWindow() const
{
	return m_hWndVm;
}
