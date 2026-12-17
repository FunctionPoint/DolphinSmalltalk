// ExceptionInfo.cpp: class ExceptionInfo (ExceptionInfo.h), a copy of the
// details of a fault.

#include "pch.h"

#include "ExceptionInfo.h"

ExceptionInfo::ExceptionInfo()
{
	ExceptionRecord = &m_exceptionRecord;
	ContextRecord = &m_contextRecord;
}

void ExceptionInfo::Copy( const EXCEPTION_POINTERS* exceptionPointers )
{
	m_exceptionRecord = *exceptionPointers->ExceptionRecord;
	m_contextRecord = *exceptionPointers->ContextRecord;
}
