#pragma once

/******************************************************************************

	File: Interpreter.h

	Description:

	Specification of the Smalltalk Interpreter

******************************************************************************/

#include "ObjectMemory.h"
#include "OopQueue.h"
#include "StExternal.h"
#include "StBehavior.h"
#include "StClassDescription.h"
#include "StBlockClosure.h"
#include "Registers.h"
#include "StackResult.h"

#include "ExternalCallFormat.h"
#include "Bytecodes.h"
#include "PrimitiveFailureCode.h"
#include "Primitive.h"
#include "MethodCache.h"
#include "ExecutionTrace.h"
#include "VmInterrupts.h"

class OverlappedCall;

class Interpreter
{
	friend class Diagnostics;
	friend class CallIn;

public:
	typedef Primitive::Function PrimitiveFp;

	///////////////////////////////////////////////////////////////////////////
	// Start-up, running and shutdown

	static bool Initialize( ImageFile& imageFile );
	// Initialise with an empty object table, which has room for the kernel and
	// the product without growing: the fault handler that grows it isn't
	// installed until the interpreter runs
	static bool InitializeEmpty();
	static bool InitializeAfterLoad();

	// Fire off the startup message
	static void SendStartup( const wchar_t* szImagePath, uintptr_t arg );

	// Run the interpreter
	static void Interpret();

	// Clear down current image, etc
	static void ShutDown();

	///////////////////////////////////////////////////////////////////////////
	// Objects referenced only from the VM (Debug builds keep them in an Array,
	// so that the object memory can account for them)

#ifdef _DEBUG
	static void AddVmReference( Oop );
	static void AddVmReference( Ote* );
	static void RemoveVmReference( Oop );
	static void RemoveVmReference( Ote* );

	// Check the reference counts of all objects (MemoryChecker::CheckReferences),
	// with the active process sized to the stack pointer for the check
	static void CheckReferences();
	// The same with asynchronous GC marked disabled, for use while the ZCT is
	// being changed: the check doesn't list an object's referrers (which
	// allocates) or assert, and sets a wrong count to the one it found
	static void CheckReferencesNoFix();

	static void ReincrementVmReferences();

	// Make the Array of the objects referenced only from the VM, and its free
	// list. The constant space must be writable.
	static void InitializeVmReferenceTable();
#endif

	///////////////////////////////////////////////////////////////////////////
	// Contexts and the stack

	static void ResizeActiveProcess();

	static void IncStackRefs( Oop* const sp );
	static void DecStackRefs( Oop* const sp );

	// The pushes and pops are Registers', on m_registers
	static SmallUinteger IndexOfSp( Oop* sp );

	///////////////////////////////////////////////////////////////////////////
	// Method lookup

	static MethodCache::Entry* FindNewMethodInClass( BehaviorOte* classPointer, const argcount_t argCount );
	static MethodCache::Entry* FindNewMethodInClassNoCache( BehaviorOte* classPointer, const argcount_t argCount );
	static MethodOte* LookupMethod( BehaviorOte* aClass, SymbolOte* selector );
	static MethodCache::Entry* MessageNotUnderstood( BehaviorOte* aClass, const argcount_t argCount );
	static void CreateActualMessage( const argcount_t argCount );

	static void ActivatePrimitiveMethod( St::CompiledMethod* methodPointer, _PrimitiveFailureCode failureCode );

	///////////////////////////////////////////////////////////////////////////
	// Garbage collection and Finalization/Bereavement Queue management

	static void SyncGc( uintptr_t gcFlags );
	static void AsyncGc( uintptr_t gcFlags );

	static bool DisableAsyncGc( bool bDisable );
	static void OnCompact();
	static void MarkRoots();

	///////////////////////////////////////////////////////////////////////////
	// Interrupts and faults

	static void SendVmInterrupt( VmInterrupt nInterrupt, Oop argPointer );
	static int OutOfMemory( const LPEXCEPTION_POINTERS pExInfo );
	static int IeeeFpHandler( _FPIEEE_RECORD* pIeeeFpException );
	static void SendZeroDivideInterrupt( const LPEXCEPTION_POINTERS pExInfo );

	///////////////////////////////////////////////////////////////////////////
	// Processes (ProcessScheduler decides which process runs; these switch to
	// it)

	// Fire the pending asynchronous events, then switch to the new process if
	// there is one. Answers whether it switched.
	static BOOL CheckProcessSwitch();

	static void YieldActiveProcess();
	static _PrimitiveFailureCode SuspendProcess( ProcessOte* oteProc );
	static BOOL Reschedule();

	// Run a process, whatever its priority, with the debugger's stepping on
	static void StepProcess( ProcessOte* oteProcess );

	// Terminate the thread of a process's overlapped call. Answers whether it
	// has one.
	static bool TerminateOverlapped( ProcessOte* oteProc );

	// Return the active process to a list on which it was previously
	// suspended - this may (if the list is a Semaphore) actually
	// leave the process in a runnable condition.
	static LinkedListOte* ResuspendActiveOn( LinkedListOte* oteList );
	static LinkedListOte* ResuspendProcessOn( ProcessOte* oteProcess, LinkedListOte* oteList );

	///////////////////////////////////////////////////////////////////////////
	// Primitives
	//
	// Each has the signature of a Primitive::Function: it is given the stack
	// pointer and the number of arguments of the message (all but a few ignore
	// the count). The primitives that don't need the interpreter's private
	// members are in classes of their own (IntegerPrimitives,
	// ProcessPrimitives, ...).

	// What a primitive that succeeded answers: the stack pointer after it
	// pops argCount arguments
	static Oop* PrimitiveSuccess( size_t argCount );

	static Oop* PrimitiveActivateMethod( Oop* const sp, primargcount_t argCount );

	// Defined in PrimitivesTable.cpp, its only user
	template <int Index>
	static Oop* PrimitiveReturnConst( Oop* const sp, primargcount_t argCount );
	static Oop* PrimitiveReturnSelf( Oop* const sp, primargcount_t argCount );
	static Oop* PrimitiveReturnLiteralZero( Oop* const sp, primargcount_t argCount );
	static Oop* PrimitiveReturnInstVar( Oop* const sp, primargcount_t argCount );
	static Oop* PrimitiveSetInstVar( Oop* const sp, primargcount_t argCount );
	static Oop* PrimitiveReturnStaticZero( Oop* const sp, primargcount_t argCount );
	static Oop* PrimitiveSetMutableInstVar( Oop* const sp, primargcount_t argCount );

	// Control Primitives
	static Oop* PrimitiveValue( Oop* const sp, primargcount_t argumentCount );
	static Oop* PrimitiveValueWithArgs( Oop* const sp, primargcount_t argCount );
	static Oop* PrimitivePerform( Oop* const sp, primargcount_t argumentCount );
	static Oop* PrimitivePerformWithArgs( Oop* const sp, primargcount_t argCount );
	static Oop* PrimitivePerformMethod( Oop* const sp, primargcount_t argCount );
	static Oop* PrimitiveReturn( Oop* const sp, primargcount_t argCount );
	static Oop* PrimitiveReturnFromInterrupt( Oop* const sp, primargcount_t argCount );
	static Oop* PrimitiveValueOnUnwind( Oop* const sp, primargcount_t argCount );

	// perform: and value with the arguments read from external memory
	static Oop* PrimitivePerformWithArgsAt( Oop* const sp, primargcount_t argCount );
	static Oop* PrimitiveValueWithArgsAt( Oop* const sp, primargcount_t argCount );

	///////////////////////////////////////////////////////////////////////////
	// Properties

	static Registers& GetRegisters();

	static St::StackFrame* ActiveFrame();

	static bool IsShuttingDown();
	static bool IsAsyncGcDisabled();
	static unsigned NumberOfProcessors(); // Logical cores
	static DWORD MainThreadId();
	static HANDLE MainThreadHandle();

	// Accessors to retrieve actual active Process (which may be waiting to be suspended)
	static ProcessOte* ActualActiveProcessPointer();
	static St::Process* ActualActiveProcess();

	///////////////////////////////////////////////////////////////////////////
	// Registers

	// All in one cache line: if they are in two, the interpreter is about 5%
	// slower
	alignas( 64 ) static Registers m_registers;

private:
#ifdef _DEBUG
	static constexpr size_t vmRefsInitial = 16;
	static constexpr size_t vmRefsGrowth = 64;
#endif

	///////////////////////////////////////////////////////////////////////////
	// Initialisation

	static bool InitializeBeforeLoad();
	// Store the handles that the image needs in the VM registry
	static void InitializeHandles();
	static void InitializeVmReferences();

	///////////////////////////////////////////////////////////////////////////
	// The bytecode interpreter (InterpreterBytecodeLoop.cpp). It keeps the interpreter's
	// registers in m_registers, where they are always up to date.

	static void ByteCodeLoop();
	static Oop* CallPrimitive( PrimitiveFp primitive, Oop* const sp, argcount_t argCount );
	static void ExecMethod( PrimitiveFp primitive, argcount_t argCount );
	static void ExecMethodOfClass( BehaviorOte* classPointer, argcount_t argCount );
	static void SendSelectorToReceiver( SymbolOte* selector, argcount_t argCount );
	static void SendLiteralSelector( size_t literalIndex, argcount_t argCount );
	static void SendLiteralSelectorToSuper( size_t literalIndex, argcount_t argCount );
	static void ActivateNewMethod( St::CompiledMethod* method, Oop* sp, Oop firstTemp );
	static void ActivateBlock( BlockOte* oteBlock, Oop* sp, Oop* const bp );
	static void ShortReturn( Oop result, Oop frameIndex );
	static void FarReturn( Oop result );
	static void StoreInstVar( size_t index, Oop value, Oop* const sp, unsigned instructionSize );
	static St::Context* OuterContext( size_t depth );

	static void SendSelectorArgumentCount( SymbolOte* selector, argcount_t count );
	static void SendSelectorToClass( BehaviorOte* classPointer, argcount_t argCount );

	static void ExecuteNewMethod( MethodOte* methodOte, argcount_t argCount );
	static void ReturnValueToCaller( Oop resultPointer, Oop contextPointer );
	static void NonLocalReturnValueTo( Oop resultPointer, Oop contextPointer );
	static void InvalidReturn( Oop resultPointer );

	static BlockOte* BlockCopy( BlockCopyExtension ext );

	static St::StackFrame* FirstFrame();

	// Push the arguments of a callback or external call, read from lpParms as
	// the descriptor describes them
	static argcount_t PushArgsAt( const St::ExternalDescriptor* descriptor, uint8_t* lpParms );

	///////////////////////////////////////////////////////////////////////////
	// Polling and stepping

	static BOOL MsgSendPoll();
	static BOOL BytecodePoll();
	static BOOL SampleInput();
	static void AbandonStepping();

	///////////////////////////////////////////////////////////////////////////
	// Faults and interrupts

	static int InterpreterExceptionFilter( const LPEXCEPTION_POINTERS info );
	static int MemoryExceptionFilter( const LPEXCEPTION_POINTERS pExInfo );
	// Tell the image that the object table has grown
	static void NotifyOtOverflow();

	static void RecoverFromFault( const LPEXCEPTION_POINTERS pExRec );
	static bool SaveContextAfterFault( const LPEXCEPTION_POINTERS info );
	static void SendExceptionInterrupt( VmInterrupt oopInterrupt, const LPEXCEPTION_POINTERS pExInfo );
	static void SendVmInterrupt( ProcessOte* processPointer, VmInterrupt nInterrupt, Oop argPointer );

	///////////////////////////////////////////////////////////////////////////
	// Process switching

	static BOOL FireAsyncEvents();
	static void SwitchTo( ProcessOte* processPointer );

	///////////////////////////////////////////////////////////////////////////
	// Properties

	// Answer whether an exception occurred in a primitive
	static bool IsInPrimitive();

	///////////////////////////////////////////////////////////////////////////
	// Data

	// Whether a primitive is executing (for the exception filters)
	static bool m_bInPrimitive;

	static DWORD m_dwThreadId; // Interpreter thread
	static HANDLE m_hThread;

	static SymbolOte* m_oopMessageSelector;

	static unsigned m_numberOfProcessors; // Logical cores

	static BOOL m_bStepping; // Flag to indicate whether to break when input sampler drops to 0
	static bool m_bAsyncGcDisabled;
	static bool m_bShutDown; // Is the interpreter shutting down?

	static size_t m_nOtOverflows;

#ifdef _DEBUG
	// List of VM referenced objects (generic mechanism for avoiding GC problems with
	// objects ref'd only from the VM)
	static Oop* m_pVmRefs;
	static SmallInteger m_nFreeVmRef;
	static SmallInteger m_nMaxVmRefs; // Current size of VM References array
#endif
};
