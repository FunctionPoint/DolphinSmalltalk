#pragma once

/******************************************************************************

	File: VmPointers.h

	Description:

	Notes:

	The VMRegistry is stored in a static data area for efficiency reasons - the
	members can be accessed with a single instruction. It also means that this
	structure cannot move, and does not need to be re-established. By storing
	these references in space managed by the ObjectMemory (i.e. inside a real
	object) we avoid reference and GC compaction problems - i.e. all the
	VM references are automatically visible to the ObjectMemory, and can be
	shared with Smalltalk code too. The Smalltalk code can freely write to this
	Array if it wants to update/replace one of the VM referenced objects.

	N.B. THIS MUST BE KEPT IN SYNC WITH THE SMALLTALK CODE IF THE SIZE CHANGES.

******************************************************************************/

#include "Bytecodes.h"

#include "StString.h"
#include "StArray.h"

// Should ideally be sized to a multiple of 16 bytes, accounting for object header size (currently 0)
struct VmPointers //: public Object
{
	union {
		struct
		{
			// 1.. Special constant objects used by the VM - DO NOT CHANGE THE ORDER OF THESE!!!!!!
			OteRef<Ote> Nil;						// 1
			OteRef<Ote> True;						// 2
			OteRef<Ote> False;						// 3
			OteRef<AnsiStringOte> EmptyString;		// 4
			OteRef<AnsiStringOte> LineDelimString; // 5
			OteRef<ArrayOte> EmptyArray;			// 6
			OteRef<BlockOte> EmptyBlock;			// 7
			OteRef<BlockOte> EmptyDebugBlock;		// 8

			OteRef<Ote> SmalltalkDictionary; // 9	- Pointer to Smalltalk variable (a variable binding)
			OteRef<SchedulerOte> Scheduler;  // 10	- Pointer to Processor object

			// 11..16
			// Selectors used by the Dolphin VM
			OteRef<SymbolOte> DoesNotUnderstandSelector; // 11
			OteRef<SymbolOte> MustBeBooleanSelector;	  // 12
			OteRef<SymbolOte> CannotReturnSelector;	  // 13
			OteRef<SymbolOte> vmiSelector;				  // 14
			OteRef<SymbolOte> InternSelector;			  // 15

			// 16..47 Array of special selectors

			OteRef<SymbolOte> specialSelectors[ NumSpecialSelectors ]; // 16..47

			// 48..50 Other selectors
			OteRef<SymbolOte> callbackPerformSymbol;			   // 48
			OteRef<SymbolOte> callbackPerformWithSymbol;		   // 49
			OteRef<SymbolOte> callbackPerformWithWithSymbol;	   // 50
			OteRef<SymbolOte> callbackPerformWithWithWithSymbol;  // 51
			OteRef<SymbolOte> callbackPerformWithArgumentsSymbol; // 52
			/**/ Oop _unusedSelector53;					   // 53
			OteRef<SymbolOte> subclassWindowSymbol;			   // 54
			OteRef<SymbolOte> instVarAtPutSymbol;				   // 55

			// 56..65
			OteRef<SymbolOte> lookupKeySymbol; // 56
			OteRef<SymbolOte> wndProcSelector; // 57

			/**/ OteRef<SymbolOte> asNumberSymbol;			// 58
													// TODO - Remove these when compiler no longer uses it.
			OteRef<SymbolOte> fullBindingForSymbol;		// 59
			OteRef<SymbolOte> allInstVarNamesSymbol;		// 60
			OteRef<SymbolOte> understandsArithmeticSymbol; // 61
			OteRef<SymbolOte> canUnderstandSymbol;			// 62
			OteRef<SymbolOte> negativeSymbol;				// 63
			OteRef<SymbolOte> evaluateExpressionSelector;	// 64
			/**/ OteRef<Ote> _unusedSelector65;			// 65

			// 66..85
			OteRef<SymbolOte> compilerNotificationCallback; // 66
			OteRef<Ote> _unusedSelector67;					 // 67

			OteRef<SymbolOte> genericCallbackSelector;					// 68
			/**/ Oop _unusedSelector69;							// 69
			OteRef<SymbolOte> virtualCallbackSelector;					// 70
			OteRef<SymbolOte> exSpecialSelectors[ NumExSpecialSends ]; // 71,72,73,74
			Oop _reservedSymbols[ 6 ];							// 75, 76,77,78,79,80

			// Classes required by IST VM
			// 81..90
			OteRef<BehaviorOte> ClassMetaclass;	  // 81
			OteRef<BehaviorOte> ClassCharacter;	  // 82
			OteRef<BehaviorOte> ClassArray;		  // 83
			OteRef<BehaviorOte> ClassAnsiString;	  // 84
			OteRef<BehaviorOte> ClassSymbol;		  // 85
			OteRef<BehaviorOte> ClassSmallInteger;	  // 86
			OteRef<BehaviorOte> ClassProcess;		  // 87
			OteRef<BehaviorOte> ClassCompiledMethod; // 88
			OteRef<BehaviorOte> ClassContext;		  // 89
			OteRef<BehaviorOte> ClassBlockClosure;	  // 90

			// 91..100
			OteRef<BehaviorOte> ClassMessage;			  // 91
			OteRef<BehaviorOte> ClassByteArray;		  // 92
			OteRef<BehaviorOte> ClassUtf16String;		  // 93 - These two previously LPI and LNI
			OteRef<BehaviorOte> ClassCompiledExpression; // 94
			OteRef<BehaviorOte> ClassExternalMethod;	  // 95
			OteRef<BehaviorOte> ClassFloat;			  // 96
			OteRef<BehaviorOte> ClassUndefinedObject;	  // 97
			OteRef<BehaviorOte> ClassVariableBinding;	  // 98 - Only required for debugging and crash dump

			OteRef<BehaviorOte> ClassSemaphore;	   // 99
			OteRef<BehaviorOte> ClassExternalAddress; // 100

			// 101..110
			OteRef<BehaviorOte> ClassExternalHandle; // 101
			OteRef<Ote> Dispatcher;				  // 102 - Actually this doesn't need to be a class at all
			OteRef<BehaviorOte> ClassLPVOID;		  // 103
			OteRef<BehaviorOte> ClassUtf8String;	  // 104
			OteRef<BehaviorOte> _unused105;		  // 105
			OteRef<BehaviorOte> _unused106;		  // 106
			OteRef<BehaviorOte> ClassLargeInteger;	  // 107 - 2's complement Large Integers (32 or more bits)
			OteRef<BehaviorOte> ClassVARIANT;		  // 107
			OteRef<BehaviorOte> ClassBSTR;			  // 108
			OteRef<BehaviorOte> ClassDATE;			  // 110

			// 111..120
			// Pointers to the OTEs of misc. objects ref'd by VM
			Oop Corpse;							// 111
			OteRef<SemaphoreOte> InputSemaphore;		// 112
			OteRef<SemaphoreOte> FinalizeSemaphore;	// 113
			OteRef<SemaphoreOte> BereavementSemaphore; // 114
			OteRef<BlockOte> MarkedBlock;				// 115
			OteRef<ArrayOte> SignalQueue;				// 116
			OteRef<ArrayOte> InterruptQueue;			// 117
			OteRef<ArrayOte> FinalizeQueue;			// 118
			OteRef<ArrayOte> BereavementQueue;			// 119
			OteRef<BehaviorOte> ClassGUID;				// 120

			// 121..126
			OteRef<HandleOte> KernelHandle;	// 121 - Kernel32 handle
			OteRef<HandleOte> VmHandle;		// 122 - Handle of VM DLL
			OteRef<HandleOte> DolphinHandle;	// 123 - Handle of Dolphin application instance
			OteRef<BehaviorOte> ClassIUnknown; // 124
			OteRef<HandleOte> WakeupEvent;		// 125 - Handle of Win32 Event object
			OteRef<ArrayOte> VmReferences;		// 126 - Created after loading bootstrap image (i.e. not in the bootstrap image)

			// 127..150

			OteRef<HandleOte> MsgWndHandle;	 // 127
			OteRef<BehaviorOte> ClassIDispatch; // 128
			Oop ImageVersionMajor;		 // 129 - MS word of image version
			Oop ImageVersionMinor;		 // 130 - LS word of image version
			Oop InterruptHotKey;		 // 131 - HOTKEYF_XXX|VK_XXX value to be used for interrupt key, e.g. Ctrl+Break = VK_CANCEL
			OteRef<HandleOte> CrtHandle;		 // 132 - Handle of CRT library linked with the VM.
			OteRef<MemManOte> MemoryManager;	 // 133 - Current memory manager object

			OteRef<BehaviorOte> ClassBYTE;		// 134
			OteRef<BehaviorOte> ClassSBYTE;	// 135
			OteRef<BehaviorOte> ClassWORD;		// 136
			OteRef<BehaviorOte> ClassSWORD;	// 137
			OteRef<BehaviorOte> ClassDWORD;	// 138
			OteRef<BehaviorOte> ClassSDWORD;	// 139
			OteRef<BehaviorOte> ClassFLOAT;	// 140
			OteRef<BehaviorOte> ClassDOUBLE;	// 141
			OteRef<BehaviorOte> ClassVARBOOL;	// 142
			OteRef<BehaviorOte> ClassCURRENCY; // 143
			OteRef<BehaviorOte> ClassDECIMAL;	// 144
			OteRef<BehaviorOte> ClassLPBSTR;	// 145
			OteRef<BehaviorOte> ClassQWORD;	// 146	Actually ULARGE_INTEGER
			OteRef<BehaviorOte> ClassSQWORD;	// 147	Actually LARGE_INTEGER
			OteRef<BehaviorOte> _unused148;	// 148	Reserved for UINT_PTR
			OteRef<BehaviorOte> _unused149;	// 149  Reserved for INT_PTR

			OteRef<SemaphoreOte> TimingSemaphore; // 150
		};
		Oop pointers[ 150 ];
	};
};

// Globally accessible pointers, but please don't write to them!
extern VmPointers Pointers;
extern VmPointers _Pointers;

// The number of object pointers in the registry
constexpr size_t NumPointers = sizeof( VmPointers ) / sizeof( Oop ) - ObjectHeaderSize;

// The members of TypedOte (Ote.h) that need Pointers. They're defined here because C++20's two-phase lookup requires
// Pointers to be declared where a template uses it, and VmPointers.h can only be included after Ote.h.
template <class T>
__forceinline bool TypedOte<T>::IsMetaclass() const
{
	return m_oteClass == Pointers.ClassMetaclass;
}

template <class T>
__forceinline bool TypedOte<T>::IsNil() const
{
	return static_cast<const void*>( this ) == Pointers.Nil.get();
}

template <class T>
inline void NilOutPointer( TypedOte<T>*& ote )
{
	ote->CountDown();
	ote = reinterpret_cast<TypedOte<T>*>( Pointers.Nil.get() );
}

template <class T>
inline void NilOutPointer( OteRef<TypedOte<T>>& ote )
{
	ote->CountDown();
	ote = reinterpret_cast<TypedOte<T>*>( Pointers.Nil.get() );
}
