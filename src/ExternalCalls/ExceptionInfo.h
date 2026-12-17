#pragma once

// ExceptionInfo.h: an EXCEPTION_POINTERS that owns copies of the exception
// record and the context it points to, so that an overlapped call can keep
// the details of a fault in its thread after the exception filter has
// returned, to report it to the interpreter.

class ExceptionInfo : public EXCEPTION_POINTERS
{
public:
	ExceptionInfo();

	// Copy the record and the context that exceptionPointers points to
	void Copy( const EXCEPTION_POINTERS* exceptionPointers );

private:
	EXCEPTION_RECORD m_exceptionRecord{};
	CONTEXT m_contextRecord{};
};
