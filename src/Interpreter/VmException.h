#pragma once

// VmException.h: the codes of the structured exceptions that the VM raises

#include "RcVm.h"

// Similar to MAKE_SCODE, but makes a customer (non-MS) exception code
#define MAKE_CUST_SCODE( sev, fac, code ) ( DWORD( ( 1 << 29 ) | MAKE_SCODE( sev, fac, code ) ) )

enum class VmExceptions : DWORD {
	// Define the exception code to jump out of Smalltalk back to caller
	CallbackExit = MAKE_CUST_SCODE( SEVERITY_SUCCESS, FACILITY_NULL, 0 ),
	CallbackUnwind = MAKE_CUST_SCODE( SEVERITY_SUCCESS, FACILITY_NULL, 1 ),
	// This is handy for forcing crash dump output when one doesn't want an actual crash
	// (useful during debugging for recording machine state, for example).
	DumpStatus = MAKE_CUST_SCODE( SEVERITY_SUCCESS, FACILITY_NULL, 2 ),
	CrtFault = MAKE_CUST_SCODE( SEVERITY_ERROR, FACILITY_NULL, IDP_CRT_FAULT ),
	RecursiveDnu = MAKE_CUST_SCODE( SEVERITY_ERROR, FACILITY_NULL, IDP_RECURSIVE_DNU ),
	StackOverflow = MAKE_CUST_SCODE( SEVERITY_ERROR, FACILITY_NULL, IDP_STACK_OVERFLOW ),
	Exit = MAKE_CUST_SCODE( SEVERITY_ERROR, FACILITY_NULL, IDP_EXIT ),
	OtFull = MAKE_CUST_SCODE( SEVERITY_ERROR, FACILITY_NULL, IDP_OT_FULL ),
	OtCommitFail = MAKE_CUST_SCODE( SEVERITY_ERROR, FACILITY_NULL, IDP_OT_COMMIT_FAIL ),
	OtReserveFail = MAKE_CUST_SCODE( SEVERITY_ERROR, FACILITY_NULL, IDP_OT_RESERVE_FAIL ),
	ZctReserveFail = MAKE_CUST_SCODE( SEVERITY_ERROR, FACILITY_NULL, IDP_ZCT_RESERVE_FAIL ),
	ZctCommitFail = MAKE_CUST_SCODE( SEVERITY_ERROR, FACILITY_NULL, IDP_ZCT_COMMIT_FAIL ),
	TerminateThread = MAKE_CUST_SCODE( SEVERITY_ERROR, FACILITY_NULL, 0x300 )
};

constexpr DWORD seVmFirst = static_cast<DWORD>( VmExceptions::CrtFault );
constexpr DWORD seVmLast = static_cast<DWORD>( VmExceptions::ZctCommitFail );
