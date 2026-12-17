#pragma once

// FaultHandler.h: what the VM does with the faults and exceptions that reach it while it runs (FaultHandler.cpp). The
// filters write a crash dump of fatal exceptions, next to the loaded image. Part of VirtualMachine, which owns it.

class VirtualMachine;

class FaultHandler
{
public:
	explicit FaultHandler( const VirtualMachine& vm );
	FaultHandler( const FaultHandler& ) = delete;
	FaultHandler& operator=( const FaultHandler& ) = delete;

	// Install the process's unhandled exception filter and the CRT's invalid parameter handler (and, in the Debug VM,
	// send CRT assertions to the debugger output) for the run, remembering the ones they replace
	void Install();

	// Put back the handlers that Install replaced
	void Restore();

	// The filter around the whole run: handles the VM's own exceptions. Exit ends the run normally; the others are fatal,
	// and get a crash dump. Copies the exception record into exRec.
	int RunFilter( EXCEPTION_POINTERS* pExceptionInfo, EXCEPTION_RECORD& exRec ) const;

	// The filter around the interpreter loop: ignores the "extra" callback unwinds and exits that pop up in the base
	// loop, which would otherwise terminate Dolphin, and writes a crash dump on request
	int IgnoreUnwindsFilter( EXCEPTION_POINTERS* pExceptionInfo ) const;

	// The CRT invalid parameter handler that Install installs: it raises the VM's CRT fault exception, which the image
	// gets as a CRTError. Dolphin.exe exports it as invalidParameterHandler (Vm.def), and VMTest checks that it is the
	// one installed. Static, because the CRT passes it no context.
	static void InvalidParameterHandler(
		wchar_t const* expression,
		wchar_t const* function,
		wchar_t const* file,
		unsigned int line,
		uintptr_t pReserved );

#ifdef _DEBUG
	// If the environment variable DOLPHIN_ASSERT_TO_STDERR is set to anything
	// but 0, send failed assertions to stderr rather than to a message box, which
	// would block a run that nobody watches. A failed assert then ends the process
	// with exit code 3; a failed ASSERT or _ASSERTE is only reported. Called
	// before anything else, so it's static: there is no VM yet.
	static void RedirectAssertions();
#endif

private:
	// The process's unhandled exception filter while the VM runs: writes a crash dump, then passes the exception on to
	// the filter that was installed before. Static, because Windows passes it no context: it finds the VM's handler
	// with VirtualMachine::Current().
	static LONG WINAPI TopLevelExceptionFilter( EXCEPTION_POINTERS* pExceptionInfo );

	const VirtualMachine& m_vm;
	LPTOP_LEVEL_EXCEPTION_FILTER m_previousTopFilter = nullptr;
	_invalid_parameter_handler m_previousInvalidParameterHandler = nullptr;
#ifdef _DEBUG
	int m_previousCrtAssertMode = 0;
#endif
};
