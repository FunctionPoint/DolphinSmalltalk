#pragma once

/******************************************************************************

	File: Registers.h

	Description:

	The Smalltalk interpreter's registers (class Registers).

******************************************************************************/

#include "ObjectMemory.h"
#include "StMethod.h"
#include "StProcess.h"
#include "StContext.h"

// The interpreter's registers (not the CPU's): the instruction, stack and base
// pointers, the active frame, method and process, and so on; and the pushes and
// pops on the active process's stack through its stack pointer. The members stay
// public and the class has no constructor, so that it's an aggregate:
// Interpreter::m_registers is initialised with braces.

class Registers
{
public:
	///////////////////////////////////////////////////////////////////////////
	// Frames and processes

	void StoreIpInFrame();	// Save down IP to active frame
	void LoadIpFromFrame(); // Load IP from active frame

	void StoreSpInFrame();	// Save down SP to active  frame
	void LoadSpFromFrame(); // Load SP from active frame

	void NewActiveProcess( ProcessOte* newProcess );

	void FetchContextRegisters();	// Load current IP/SP from active frame
	void StoreContextRegisters();	// Save down current IP/SP to active frame
	void StoreSuspendedFrame();		// Save active frame back to process as top frame
	void LoadSuspendedFrame();		// Restore process suspended frame as active frame
	void PrepareToSuspendProcess(); // Resize proc, update suspended frame, and store context to that frame
	void PrepareToResumeProcess();	// Resize proc, update suspended frame, and store context to that frame
	void ResizeProcess();

	///////////////////////////////////////////////////////////////////////////
	// The stack
	//
	// A pushed object's reference from the stack isn't counted. A new object
	// (reference count 0) must be pushed with PushNewObject, which adds it to
	// the Zero Count Table once it is on the stack (so that a ZCT reconcile
	// sees the reference), and an object that may be new with PushUnknown.

	// Push a SmallInteger or an object
	void Push( Oop object );
	// Push an object known not to be a SmallInteger
	void PushObject( Ote* object );
	// Push a new object, or a SmallInteger
	void PushNewObject( Oop object );
	void PushNewObject( Ote* object );
	// Push an object that may be new
	void PushUnknown( Oop object );

	void PushNil();
	void PushBool( BOOL value );
	// Push a value known to fit in a SmallInteger
	void PushSmallInteger( SmallInteger value );
	void PushUint32( uint32_t value );
	void PushInt32( int32_t value );
	void PushUintPtr( uintptr_t value );
	void PushIntPtr( intptr_t value );
	void PushFloat( double value );
	// Push a new ExternalHandle, or nil for a null handle
	void PushHandle( HANDLE handle );
	// Push a new string, or nil for a null pointer
	void PushAnsiString( const char* string );
	void PushUtf16String( const wchar_t* string );

	// Drop the top count elements. Objects above the stack pointer aren't
	// referenced from it, so it is necessary to ensure that no objects whose
	// only reference is from there are left (which is why there's no unpop)
	void Pop( size_t count );
	// Pop the top element and answer it
	Oop PopTop();
	// Pop the top element and count up its reference (now held by the caller)
	Oop PopAndCountUp();

	///////////////////////////////////////////////////////////////////////////
	// Properties

	// The stack index of the active frame, as thisContext and a frame's m_caller
	// hold it
	Oop ActiveFrameOop();
	St::StackFrame& ActiveFrame();

	///////////////////////////////////////////////////////////////////////////
	// Data

	St::Process* m_pActiveProcess;
	St::CompiledMethod* m_pMethod;
	uint8_t* m_instructionPointer;
	St::StackFrame* m_pActiveFrame;
	Oop* m_stackPointer;
	Oop* m_basePointer;

	// These are the only Oops the VM refererences without ref. counting them (for performance)
	MethodOte* m_oopNewMethod;
	ProcessOte* m_oteActiveProcess;
};
