#pragma once

// FatalExit.h: ending the VM after an error it can't recover from
// (FatalExit.cpp). Raise and Exit raise one of the VM's own noncontinuable
// exceptions (VmException.h), which the run's exception filters catch
// (VirtualMachine::Run); the Report... functions then show the error's message
// and end the process. Stateless: each call formats into a buffer of its own.

class FatalExit
{
public:
	// Raise the VM's fatal error exception for the error message code (a
	// string resource, which is also the exception's code), with the
	// arguments for the message (integers or pointers), each of which becomes
	// one ULONG_PTR of the exception's information
	template <typename... Args>
	[[noreturn]] static void Raise( int code, Args... args )
	{
		// One extra element, so that the array isn't empty without arguments
		const ULONG_PTR values[ sizeof...( Args ) + 1 ] = { AsArgument( args )..., 0 };
		RaiseArray( code, sizeof...( Args ), values );
	}

	// End the run normally, with the process exit code exitCode (raises the
	// VM's Exit exception, which VirtualMachine::Run catches)
	[[noreturn]] static void Exit( int exitCode );

	// Show the message of one of the VM's fatal error exceptions (raised by
	// Raise), formatted with the exception's arguments, and end the process
	[[noreturn]] static void ReportException( const EXCEPTION_RECORD& exRec );

	// Write a crash dump for a system exception that the VM can't handle, show
	// its message (from ntdll) and where the dump went, and end the process
	[[noreturn]] static void ReportSystemException( EXCEPTION_POINTERS* exInfo );

private:
	template <typename T>
	static ULONG_PTR AsArgument( T arg )
	{
		if constexpr( std::is_pointer_v<T> )
			return reinterpret_cast<ULONG_PTR>( arg );
		else
			return static_cast<ULONG_PTR>( arg );
	}

	[[noreturn]] static void RaiseArray( int code, size_t count, const ULONG_PTR* args );

	// End the process with msg, shown by Windows (FatalAppExitW)
	[[noreturn]] static void End( const wchar_t* msg );
};
