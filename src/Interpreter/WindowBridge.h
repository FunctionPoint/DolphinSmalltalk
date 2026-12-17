#pragma once

// WindowBridge.h: the VM's own Windows windowing (WindowBridge.cpp): its message-only window, through which other
// threads make synchronous callbacks into Smalltalk on the main thread; the CBT hook that hands the window the image is
// creating (primitiveHookWindowCreate) to Smalltalk to be subclassed before it gets any messages; and the dialog
// procedure of the image's dialogs. The window procedure of the image's windows is a call into Smalltalk, in CallIn.
// Part of VirtualMachine, which owns it (VirtualMachine::Current().Windows()).

#include "PrimitiveFailureCode.h"
#include "OteTypes.h"

class WindowBridge
{
public:
	// The messages the VM's window handles
	enum class VmMessage : UINT {
		Sync = WM_USER, // A message for the window procedure (CallIn::WndProc)
		SyncCallback,	// A callback (GenericCallback) from another thread
		SyncVirtual		// A COM vtable call (VirtualCallback) from another thread
	};

	WindowBridge() = default;
	WindowBridge( const WindowBridge& ) = delete;
	WindowBridge& operator=( const WindowBridge& ) = delete;

	// Create and destroy the VM's message-only window
	bool CreateVmWindow();
	void DestroyVmWindow();

	// Install and remove the hook that catches window creations on the main thread
	bool InstallCreateHook();
	void RemoveCreateHook();

	// The window under construction is a GC root (nil when there is none)
	void InitializeAfterLoad();
	void MarkRoots();
	void OnCompact();
	void ReincrementReferences();

	// Hook (arg true) or unhook (arg false) the creation of window, so that it is subclassed as soon as Windows creates
	// it; arg nil forcibly removes another window's hook. Answers NoError, or why the primitive fails.
	_PrimitiveFailureCode HookWindowCreate( Ote* window, Oop arg );

	// The dialog procedure of the image's dialogs: all their messages go through CallIn::WndProc, so this only acts as a
	// target for default processing. Dolphin.exe exports it as DlgProc (Vm.def).
	static LRESULT CALLBACK DialogProc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam );

	HWND VmWindow() const;

private:
	static LRESULT CALLBACK VmWindowProc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam );
	static LRESULT CALLBACK CbtFilterHook( int code, WPARAM wParam, LPARAM lParam );
	void SubclassWindow( Ote* window, HWND hWnd );

	ATOM m_vmWindowClass = 0;
	HWND m_hWndVm = NULL;
	HHOOK m_hHookOldCbtFilter = NULL;
	Ote* m_underConstruction = nullptr; // Window currently under construction
};
