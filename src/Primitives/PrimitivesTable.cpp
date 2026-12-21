// PrimitivesTable.cpp: the primitive table (PrimitivesTable.h), which lists the
// function of each primitive by its index. The image refers to the primitives by
// these numbers, so they must not change.

#include "pch.h"
#include "Ist.h"
#include "ObjectMemory.h"
#include "Interpreter.h"
#include "PrimitivesTable.h"
#include "FloatPrimitives.h"
#include "IntegerPrimitives.h"
#include "LargeIntegerPrimitives.h"
#include "StringPrimitives.h"
#include "StreamPrimitives.h"
#include "ExternalBufferPrimitives.h"
#include "BytePrimitives.h"
#include "ObjectPrimitives.h"
#include "SearchPrimitives.h"
#include "OlePrimitives.h"
#include "AllocationPrimitives.h"
#include "MemoryPrimitives.h"
#include "TimerPrimitives.h"
#include "LookupPrimitives.h"
#include "WindowPrimitives.h"
#include "ProcessPrimitives.h"
#include "SystemPrimitives.h"
#include "CallbackPrimitives.h"
#include "ExternalCalls.h"
#include "VmPointers.h"

// The quick primitives that answer nil, false or true (the well-known objects
// at Index in VmPointers), unless the debugger is stepping
template <int Index>
Oop* Interpreter::PrimitiveReturnConst( Oop* const sp, primargcount_t argCount )
{
	Oop* newSp = sp - argCount;
	if( !m_bStepping ) {
		*newSp = Pointers.pointers[ Index - 1 ];
		return newSp;
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::DebugStep );
	}
}

extern "C" alignas( 16 ) const Primitive::Function primitivesTable[ 256 ] = {
	Interpreter::PrimitiveActivateMethod,																		   // case 0:   All methods without specific primitive
	Interpreter::PrimitiveReturnSelf,																			   // case 1:    ^self
	Interpreter::PrimitiveReturnConst<2>,																		   // case 2:    ^false
	Interpreter::PrimitiveReturnConst<3>,																		   // case 3:    ^true
	Interpreter::PrimitiveReturnConst<1>,																		   // case 4:    ^nil
	Interpreter::PrimitiveReturnLiteralZero,																	   // case 5:    ^<literal>
	Interpreter::PrimitiveReturnInstVar,																		   // case 6:    ^<inst-var>
	Interpreter::PrimitiveSetInstVar,																			   // case 7:    <inst-var> := <arg>
	Interpreter::PrimitiveReturnStaticZero,																		   // case 8:    ^<static-var>
	IntegerPrimitives::Multiply,																				   // case 9:   SmallInteger>>#*
	IntegerPrimitives::Divide,																					   // case 10:  SmallInteger>>#/
	IntegerPrimitives::Mod,																						   // case 11:  SmallInteger>>#'\\'
	IntegerPrimitives::Div,																						   // case 12:  SmallInteger>>#//
	IntegerPrimitives::Quo,																						   // case 13:  SmallInteger>>#quo:
	IntegerPrimitives::Subtract,																				   // case 14:  SmallInteger>>#-
	IntegerPrimitives::Add,																						   // case 15:  SmallInteger>>#+
	IntegerPrimitives::Equal,																					   // case 16:  SmallInteger>>#=
	IntegerPrimitives::Compare<std::greater_equal<SmallInteger>{}, true>,										   // case 17:  SmallInteger>>#>=
	IntegerPrimitives::Compare<std::less<SmallInteger>{}, false>,												   // case 18:  SmallInteger>>#<
	IntegerPrimitives::Compare<std::greater<SmallInteger>{}, true>,												   // case 19:  SmallInteger>>#>
	IntegerPrimitives::Compare<std::less_equal<SmallInteger>{}, false>,											   // case 20:  SmallInteger>>#<=
	LargeIntegerPrimitives::IdentityZeroOp<LargeIntegerPrimitives::Add, LargeIntegerPrimitives::AddSingle, LargeIntegerPrimitives::AddInt64>,		   // case 21:  LargeInteger>>#+
	LargeIntegerPrimitives::IdentityZeroOp<LargeIntegerPrimitives::Sub, LargeIntegerPrimitives::SubSingle, LargeIntegerPrimitives::SubInt64>,		   // case 22:  LargeInteger>>#-
	LargeIntegerPrimitives::Compare<true, false>,																   // case 23:  LargeInteger>>#<
	LargeIntegerPrimitives::Compare<false, false>,																   // case 24:  LargeInteger>>#>
	LargeIntegerPrimitives::Compare<true, true>,																   // case 25:  LargeInteger>>#<=
	LargeIntegerPrimitives::Compare<false, true>,																   // case 26:  LargeInteger>>#>=
	LargeIntegerPrimitives::Equal,																				   // case 27:  LargeInteger>>#=
	LargeIntegerPrimitives::UnaryOp<LargeIntegerPrimitives::Normalize>,											   // case 28:  LargeInteger>>normalize
	LargeIntegerPrimitives::AbsorbingZeroOp<LargeIntegerPrimitives::Mul, LargeIntegerPrimitives::MulSingle, LargeIntegerPrimitives::MulInt64>,	   // case 29:  LargeInteger>>#*
	LargeIntegerPrimitives::Divide,																				   // case 30:  LargeInteger>>#/
	LargeIntegerPrimitives::Mod,																				   // case 31:  LargeInteger>>#\\ (modulo)
	LargeIntegerPrimitives::Div,																				   // case 32:  LargeInteger>>#//
	LargeIntegerPrimitives::Quo,																				   // case 33:  LargeInteger>>#quo:
	LargeIntegerPrimitives::AbsorbingZeroOp<LargeIntegerPrimitives::BitAnd, LargeIntegerPrimitives::BitAndSingle, LargeIntegerPrimitives::BitAndInt64>, // case 34:  LargeInteger>>#bitAnd:
	LargeIntegerPrimitives::IdentityZeroOp<LargeIntegerPrimitives::BitOr, LargeIntegerPrimitives::BitOrSingle, LargeIntegerPrimitives::BitOrInt64>,	   // case 35:  LargeInteger>>#bitOr:
	LargeIntegerPrimitives::IdentityZeroOp<LargeIntegerPrimitives::BitXor, LargeIntegerPrimitives::BitXorSingle, LargeIntegerPrimitives::BitXorInt64>,  // case 36:  LargeInteger>>#bitXor:
	LargeIntegerPrimitives::BitShift,																			   // case 37:  LargeInteger>>#bitShift
	LargeIntegerPrimitives::BitInvert,																			   // case 38:  LargeInteger>>#bitInvert
	LargeIntegerPrimitives::UnaryOp<LargeIntegerPrimitives::Negate>,											   // case 39:  LargeInteger>>#negate
	IntegerPrimitives::BitOp<std::bit_and<Oop>{}>,																   // case 40:  SmallInteger>>#bitAnd:
	IntegerPrimitives::BitOp<std::bit_or<Oop>{}>,																   // case 41:  SmallInteger>>#bitOr:
	IntegerPrimitives::BitOp<IntegerPrimitives::BitXor>,														   // case 42:  SmallInteger>>#bitXor:
	IntegerPrimitives::BitShift,																				   // case 43:  SmallInteger>>#bitShift:
	IntegerPrimitives::PrintString,																				   // case 44:  SmallInteger>>#printString
	FloatPrimitives::Compare<std::greater<double>{}>,															   // case 45:  Float>>#>
	FloatPrimitives::Compare<std::greater_equal<double>{}>,														   // case 46:  Float>>#>=
	FloatPrimitives::Compare<std::equal_to<double>{}>,															   // case 47:  Float>>#=
	ExternalCalls::OverlappedDllCall,																			   // case 48:  Overlapped FFI call primitive
	Interpreter::PrimitiveSetMutableInstVar,																	   // case 49:  <mutable inst var> := arg
	AllocationPrimitives::CopyFromTo,																			   // case 50:  ArrayedCollection>>#copyFrom:to:
	StringPrimitives::Compare<StringPrimitives::CmpA, StringPrimitives::CmpW>,									   // case 51:  String>>#trueCompare:
	StringPrimitives::NextIndexOfFromTo,																		   // case 52:  String>>#nextIdentityIndexOf:from:to:
	LargeIntegerPrimitives::HighBit,																			   // case 53:  LargeInteger>>#highBit
	IntegerPrimitives::HighBit,																					   // case 54:  SmallInteger>>#highBit
	BytePrimitives::Equal,																						   // case 55:  ByteArray>>#=
	StringPrimitives::Compare<StringPrimitives::CmpIgnoreCaseA, StringPrimitives::CmpIgnoreCaseW>,								   // case 56:  String>>#_collate:
	ObjectPrimitives::IsKindOf,																					   // case 57:  Object>>#isKindOf:
	MemoryPrimitives::AllSubinstances,																			   // case 58:  Behavior>>#primAllSubinstances
	SearchPrimitives::NextIndexOfFromTo,																		   // case 59:  Object>>#basicIdentityIndexOf:from:to:, ArrayedCollection>>#nextIdentityIndexOf:from:to:
	ObjectPrimitives::BasicAt,																					   // case 60:  Object>>#at:, Object>>#basicAt:, String>>#byteAt:, ArrayedCollection>>#at:, ArrayedCollection>>#lookup:
	ObjectPrimitives::BasicAtPut,																				   // case 61:  Object>>#at:put:, Object>>#basicAt:put:, String>>#byteAt:put:, ArrayedCollection>>#at:put:
	ObjectPrimitives::Size,																						   // case 62:  Object>>#size, Object>>#basicSize, ArrayedCollection>>#size
	StringPrimitives::At,																						   // case 63:  String>>#at:
	StringPrimitives::AtPut,																					   // case 64:  String>>#at:put:
	StreamPrimitives::Next,																						   // case 65:  ReadStream>>#next[Available], FileStream>>#next[Available], ReadWriteStream>>#next[Available]
	StreamPrimitives::NextPut,																					   // case 66:  WriteStream>>#nextPut:, FileStream>>#primitiveNextPut:, WriteStream>>#primitiveNextPut:
	StreamPrimitives::AtEnd,																					   // case 67:  PositionableStream>>#atEnd
	Interpreter::PrimitiveReturnFromInterrupt,																	   // case 68:  ProcessorScheduler>>iret:list:
	ObjectPrimitives::SetSpecialBehavior,																		   // case 69:  Object>>#setSpecialBehavior:
	AllocationPrimitives::New,																					   // case 70:  Behavior>>#new, Behavior>>#basicNew
	AllocationPrimitives::NewWithArg,																			   // case 71:  Behavior>>#new:, Behavior>>#basicNew:, String class>>#new:
	ObjectPrimitives::Become,																					   // case 72:  Object>>#become:, Object>>#swappingBecome:
	ObjectPrimitives::InstVarAt,																				   // case 73:  Object>>#instVarAt:
	ObjectPrimitives::InstVarAtPut,																				   // case 74:  Object>>#instVarAt:put:
	ObjectPrimitives::BasicIdentityHash,																		   // case 75:  Object>>#basicIdentityHash
	AllocationPrimitives::NewPinned,																			   // case 76:  Behavior>>#newFixed:, Behavior>>#basicNewFixed:, String class>>#newFixed:
	MemoryPrimitives::AllInstances,																				   // case 77:  Behavior>>#primAllInstances
	Interpreter::PrimitiveReturn,																				   // case 78:  ProcessorScheduler>>#returnValue:toFrame:
	Interpreter::PrimitiveValueOnUnwind,																		   // case 79:  BlockClosure>>#valueOnUnwind:
	ExternalCalls::VirtualCall,																					   // case 80:  C++ virtual (and COM method) FFI calls
	Interpreter::PrimitiveValue,																				   // case 81:  BlockClosure>>#value, BlockClosure>>(value:)+
	Interpreter::PrimitiveValueWithArgs,																		   // case 82:  BlockClosure>>#valueWithArguments:
	Interpreter::PrimitivePerform,																				   // case 83:  Object>>#perform:(with:)*
	Interpreter::PrimitivePerformWithArgs,																		   // case 84:  Object>>#perform:withArguments:
	ProcessPrimitives::Signal,																					   // case 85:  Semaphore>>#signal
	ProcessPrimitives::Wait,																					   // case 86:  Semaphore>>#wait:ret:
	ProcessPrimitives::Resume,																					   // case 87:  Process>>#resume[:]
	ProcessPrimitives::Suspend,																					   // case 88:  Process>>#suspend
	LookupPrimitives::FlushCache,																				   // case 89:  Behavior>>#flushCache
	AllocationPrimitives::NewVirtual,																			   // case 90:  Behavior>>#new:max:
	ProcessPrimitives::Terminate,																				   // case 91:  Process>>#primTerminate
	ProcessPrimitives::SetPriority,																				   // case 92:  Process>>#priority:
	SystemPrimitives::RegistryAtPut,																			   // case 93:  VMLibrary>>#primRegistryAt:put:
	SystemPrimitives::SampleInterval,																			   // case 94:  InputState>>#primSampleInterval:
	ProcessPrimitives::EnableInterrupts,																		   // case 95:  ProcessorScheduler>>#enableAsyncEvents:
	ExternalCalls::DllCall,																						   // case 96:  FFI call primitive
	SystemPrimitives::Snapshot,																					   // case 97:  SessionManager>>#primSnapshot:backup:type:maxObjects:
	ProcessPrimitives::QueueInterrupt,																			   // case 98:  Process>queueInterrupt:with:
	ProcessPrimitives::SetSignals,																				   // case 99:  Semaphore>>#primSetSignals:
	TimerPrimitives::SignalAtTick,																				   // case 100: Delay class>>signalTimerAfter:
	ObjectPrimitives::Resize,																					   // case 101: Object>>resize:, Object>>#basicResize:, ArrayedCollection>>#resize:
	ObjectPrimitives::ChangeBehavior,																			   // case 102: Object>>#becomeA:, Object>>#becomeAn:
	ExternalBufferPrimitives::AddressOf,																		   // case 103: Object>>#yourAddress
	CallbackPrimitives::Return,																					   // case 104: ProcessorScheduler>>#primReturn:callback:
	ProcessPrimitives::SingleStep,																				   // case 105: Process>>#primStep:
	BytePrimitives::Hash,																						   // case 106: ByteArray>>#hash, String>>#hash, LargeInteger>>#hash
	CallbackPrimitives::Unwind,																					   // case 107: ProcessorScheduler>>#primUnwindCallback
	WindowPrimitives::HookWindowCreate,																			   // case 108: View>>primHookWindowCreate:
	IntegerPrimitives::HashMultiply,																			   // case 109: Integer>>#hashMultiply, SmallInteger>>#identityHash, SmallInteger>>#hash
	ObjectPrimitives::Identical,																				   // case 110: Object>#==, Object>>#=
	ObjectPrimitives::Class,																					   // case 111: Object>>#class, Object>>#basicClass
	MemoryPrimitives::CollectGarbage,																			   // case 112: MemoryManager>>#primCollectGarbage:
	SystemPrimitives::Quit,																						   // case 113: SessionManager>>#primQuit:
	Interpreter::PrimitivePerformWithArgsAt,																	   // case 114: Object>>#perform:withArgumentsAt:descriptor:
	MemoryPrimitives::Compact,																					   // case 115: MemoryManager>>#primCompact
	Interpreter::PrimitivePerformMethod,																		   // case 116: CompiledCode>>#value:withArguments:
	Interpreter::PrimitiveValueWithArgsAt,																		   // case 117: BlockClosure>>#valueWithArgumentsAt:descriptor:
	MemoryPrimitives::DequeueForFinalization,																	   // case 118: MemoryManager>>#dequeueForFinalization
	MemoryPrimitives::DequeueBereaved,																			   // case 119: MemoryManager>>#dequeueBereavementInto:
	ExternalBufferPrimitives::IntegerAtOffset<uint32_t, StackResult::SmallValue>,								   // case 120: ByteArray>>#dwordAtOffset:
	ExternalBufferPrimitives::UInt32AtOffsetPut,																   // case 121: ByteArray>>#dwordAtOffset:put:
	ExternalBufferPrimitives::IntegerAtOffset<int32_t, StackResult::SmallValue>,									   // case 122: ByteArray>>#sdwordAtOffset:
	ExternalBufferPrimitives::Int32AtOffsetPut,																	   // case 123: ByteArray>>#sdwordAtOffset:put:
	ExternalBufferPrimitives::IntegerAtOffset<uint16_t, StackResult::SmallValue>,								   // case 124: ByteArray>>#wordAtOffset:
	ExternalBufferPrimitives::IntegerAtOffsetPut<uint16_t, 0x0, 0xffff>,										   // case 125: ByteArray>>#wordAtOffset:put:
	ExternalBufferPrimitives::IntegerAtOffset<int16_t, StackResult::SmallValue>,								   // case 126: ByteArray>>#swordAtoffset:
	ExternalBufferPrimitives::IntegerAtOffsetPut<int16_t, -0x8000, 0x7fff>,										   // case 127: ByteArray>>#swordAtOffset:put:

	ExternalBufferPrimitives::FloatAtOffset<double>,										 // case 128: ByteArray>>#doubleAtOffset:
	ExternalBufferPrimitives::FloatAtOffsetPut<double>,										 // case 129: ByteArray>>#doubleAtOffset:put:
	ExternalBufferPrimitives::FloatAtOffset<float>,											 // case 130: ByteArray>>#floatAtOffset:
	ExternalBufferPrimitives::FloatAtOffsetPut<float>,										 // case 131: ByteArray>>#floatAtOffset:put:
	ExternalBufferPrimitives::IndirectIntegerAtOffset<uint8_t, StackResult::SmallValue>,	 // case 132: ExternalAddress>>#byteAtOffset:
	ExternalBufferPrimitives::IndirectIntegerAtOffsetPut<uint8_t, 0, 255>,					 // case 133: ExternalAddress>>#byteAtOffset:put:
	ExternalBufferPrimitives::IndirectIntegerAtOffset<uint32_t, StackResult::SmallValue>,	 // case 134: ExternalAddress>>#dwordAtOffset:
	ExternalBufferPrimitives::IndirectUInt32AtOffsetPut,									 // case 135: ExternalAddress>>#dwordAtOffset:put:
	ExternalBufferPrimitives::IndirectIntegerAtOffset<int32_t, StackResult::SmallValue>,		 // case 136: ExternalAddress>>#sdwordAtOffset:
	ExternalBufferPrimitives::IndirectInt32AtOffsetPut,										 // case 137: ExternalAddress>>#sdwordAtOffset:put:
	ExternalBufferPrimitives::IndirectIntegerAtOffset<uint16_t, StackResult::SmallValue>,	 // case 138: ExternalAddress>>#wordAtOffset:
	ExternalBufferPrimitives::IndirectIntegerAtOffsetPut<uint16_t, 0, 0xffff>,				 // case 139: ExternalAddress>>#wordAtOffset:put:
	ExternalBufferPrimitives::IndirectIntegerAtOffset<int16_t, StackResult::SmallValue>,	 // case 140: ExternalAddress>>#swordAtOffset:
	ExternalBufferPrimitives::IndirectIntegerAtOffsetPut<int16_t, -0x8000, 0x7fff>,			 // case 141: ExternalAddress>>#swordAtOffset:put:
	BytePrimitives::ReplaceBytes,															 // case 142: ByteArray|String>>#replaceBytesOf:from:to:startingAt:
	BytePrimitives::IndirectReplaceBytes,													 // case 143: ExternalAddress>>#replaceBytesOf:from:to:startingAt:
	StreamPrimitives::NextInt32,															 // case 144: PositionableStream>>#newSDWORD
	IntegerPrimitives::AnyMask,																 // case 145: SmallInteger>>#anyMask:
	IntegerPrimitives::AllMask,																 // case 146: SmallInteger>>#allMask:
	ObjectPrimitives::IdentityHash,															 // case 147: Object>>#identityHash
	LookupPrimitives::LookupMethod,															 // case 148: Behavior>>#lookupMethod:
	SearchPrimitives::StringSearch,															 // case 149: String>>#findString:startingAt:
	ProcessPrimitives::UnwindInterrupt,														 // case 150: ProcessorScheduler>>#primUnwindInterrupt
	ObjectPrimitives::ExtraInstanceSpec,													 // case 151: Behavior>>#extraInstanceSpec
	IntegerPrimitives::LowBit,																 // case 152: SmallInteger>>#lowBit
	MemoryPrimitives::AllReferences,														 // case 153: Object>>#allReferences
	MemoryPrimitives::OneWayBecome,															 // case 154: Object>>#oneWayBecome:
	AllocationPrimitives::ShallowCopy,														 // case 155: Object>>#shallowCopy, Object>>#basicShallowCopy
	ProcessPrimitives::YieldActive,															 // case 156: ProcessorScheduler>>#yield
	AllocationPrimitives::NewInitialized,													 // case 157: e.g. Point class>>#x:y:
	IntegerPrimitives::ByteAt,																 // case 158: SmallInteger>>#byteAt:
	ExternalBufferPrimitives::LongDoubleAtOffset,											 // case 159: ByteArray>>#longDoubleAtOffset:
	FloatPrimitives::BinaryOp<std::plus<double>{}>,											 // case 160: Float>>#+
	FloatPrimitives::BinaryOp<std::minus<double>{}>,										 // case 161: Float>>#-
	FloatPrimitives::Compare<std::less<double>{}>,											 // case 162: Float>>#<
	Primitive::Unused,																		 // case 163:
	FloatPrimitives::BinaryOp<std::multiplies<double>{}>,									 // case 164: Float>>#*
	FloatPrimitives::BinaryOp<std::divides<double>{}>,										 // case 165: Float>>#/
	FloatPrimitives::TruncationOp<FloatPrimitives::Truncate>,								 // case 166: Float>>#truncated
	LargeIntegerPrimitives::AsFloat,														 // case 167: LargeInteger>>#asFloat
	FloatPrimitives::AsFloat,																 // case 168: SmallInteger>>#asFloat
	MemoryPrimitives::ObjectCount,															 // case 169: MemoryManager>>#objectCount
	ExternalBufferPrimitives::StructureIsNull,												 // case 170: ExternalStructure>>#isNull
	ExternalBufferPrimitives::BytesIsNull,													 // case 171: ExternalIntegerBytes>>isNull
	OlePrimitives::VariantValue,															 // case 172: Variant>>#value
	StreamPrimitives::NextPutAll,															 // case 173: WriteStream>>#basicNextPutAll:, WriteStream>>#nextPutAll:
	TimerPrimitives::MillisecondClock,														 // case 174: MemoryManager>>#millisecondClock, InputState>>#millisecondClodkValue, Delay class>>#millisecondClockValue
	Primitive::Unused,																		 // case 175:
	ProcessPrimitives::StackAtPut,															 // case 176: Process>>#at:put:, Process>>#basicAt:put:
	ObjectPrimitives::GetImmutable,															 // case 177: Object>>#isImmutable
	ObjectPrimitives::SetImmutable,															 // case 178: Object>>#isImmutable:
	MemoryPrimitives::InstanceCounts,														 // case 179: MemoryManager>>#primInstanceStats:
	ExternalBufferPrimitives::IntegerAtOffset<uintptr_t, StackResult::UIntPtr>,				 // case 180: ByteArray>>#uintPtrAtOffset:
	ExternalBufferPrimitives::UIntPtrAtOffsetPut,											 // case 181: ByteArray>>#uintPtrAtOffset:put:
	ExternalBufferPrimitives::IntegerAtOffset<intptr_t, StackResult::IntPtr>,				 // case 182: ByteArray>>#intptrAtOffset:
	ExternalBufferPrimitives::IntPtrAtOffsetPut,											 // case 183: ByteArray>>#intPtrAtOffset:put:
	ExternalBufferPrimitives::IndirectIntegerAtOffset<uintptr_t, StackResult::UIntPtr>,		 // case 184: ExternalAddress>>#intptrAtOffset:
	ExternalBufferPrimitives::IndirectUIntPtrAtOffsetPut,									 // case 185: ExternalAddress>>#uintPtrAtOffset:put:
	ExternalBufferPrimitives::IndirectIntegerAtOffset<intptr_t, StackResult::IntPtr>,		 // case 186: ExternalAddress>>#intptrAtOffset:
	ExternalBufferPrimitives::IndirectIntPtrAtOffsetPut,									 // case 187: ExternalAddress>>#intPtrAtOffset:put:
	ObjectPrimitives::ReplacePointers,														 // case 188: Array>>#replaceElementsOf:from:to:startingAt:
	TimerPrimitives::MicrosecondClock,														 // case 189: Delay>>#microsecondClockValue, Delay class>>#microsecondClockValue
	AllocationPrimitives::NewFromStack,														 // case 190: Array class>>#newFromStack:
	ExternalBufferPrimitives::IntegerAtOffset<uint64_t, StackResult::Unsigned64>,			 // case 191: ByteArray>>#qwordAtOffset:
	ExternalBufferPrimitives::IntegerAtOffset<int64_t, StackResult::Signed64>,				 // case 192: ByteArray>>#sqwordAtOffset:
	FloatPrimitives::UnaryOp<FloatPrimitives::Sin>,											 // case 193: Float>>#sin
	FloatPrimitives::UnaryOp<FloatPrimitives::Tan>,											 // case 194: Float>>#tan
	FloatPrimitives::UnaryOp<FloatPrimitives::Cos>,											 // case 195: Float>>#cos
	FloatPrimitives::UnaryOp<FloatPrimitives::ArcSin>,										 // case 196: Float>>#arcSin
	FloatPrimitives::UnaryOp<FloatPrimitives::ArcTan>,										 // case 197: Float>>#arcTan
	FloatPrimitives::UnaryOp<FloatPrimitives::ArcCos>,										 // case 198: Float>>#arcCos
	FloatPrimitives::BinaryOp<FloatPrimitives::Atan2>,										 // case 199: Float>>#acTan:
	FloatPrimitives::UnaryOp<FloatPrimitives::Log>,											 // case 200: Float>>#ln
	FloatPrimitives::UnaryOp<FloatPrimitives::Exp>,											 // case 201: Float>>#exp
	FloatPrimitives::UnaryOp<FloatPrimitives::Sqrt>,										 // case 202: Float>>#sqrt
	FloatPrimitives::UnaryOp<FloatPrimitives::Log10>,										 // case 203: Float>>#log
	FloatPrimitives::TimesTwoPower,															 // case 204: Float>>#timesTwoPower:
	FloatPrimitives::UnaryOp<FloatPrimitives::Abs>,											 // case 205: Float>>#abs
	FloatPrimitives::BinaryOp<FloatPrimitives::Pow>,										 // case 206: Float>>#raisedTo:
	FloatPrimitives::TruncationOp<FloatPrimitives::Floor>,									 // case 207: Float>>#floor
	FloatPrimitives::TruncationOp<FloatPrimitives::Ceiling>,								 // case 208: Float>>#ceiling
	FloatPrimitives::Exponent,																 // case 209: Float>>#exponent
	FloatPrimitives::UnaryOp<FloatPrimitives::Negated>,										 // case 210: Float>>#negated
	FloatPrimitives::Classify,																 // case 211: Float>>#fpClass
	FloatPrimitives::UnaryOp<FloatPrimitives::FractionPart>,								 // case 212: Float>>#fractionPart
	FloatPrimitives::UnaryOp<FloatPrimitives::IntegerPart>,									 // case 213: Float>>#integerPart
	FloatPrimitives::Compare<std::less_equal<double>{}>,									 // case 214: Float>>#<=
	StringPrimitives::AsUtf16String,														 // case 215: String>>#asUtf16String
	StringPrimitives::AsUtf8String,															 // case 216: String>>#asUtf8String
	StringPrimitives::AsAnsiString,															 // case 217: String>>#asAnsiString
	StringPrimitives::Concatenate,															 // case 218: String>>#,
	StringPrimitives::Equal,																 // case 219: String>>#=
	StringPrimitives::Compare<StringPrimitives::CmpOrdinalA, StringPrimitives::CmpOrdinalW>, // case 220: String>>#_cmp:
	StreamPrimitives::BasicNext,															 // case 221: ReadStream|FileStream|ReadWriteStream>>#basicNext, ReadStream>>#basicNextAvailable
	StreamPrimitives::BasicNextPut,															 // case 222: WriteStream>>#basicNextPut:, FileStream|WriteStream>>#primitiveBasicNextPut:
	StringPrimitives::AsUtf32String,														 // case 223: Currently unimplemented/unused
	Primitive::Unused,																		 // case 224:
	Primitive::Unused,																		 // case 225:
	Primitive::Unused,																		 // case 226:
	Primitive::Unused,																		 // case 227:
	Primitive::Unused,																		 // case 228:
	Primitive::Unused,																		 // case 229:
	Primitive::Unused,																		 // case 230:
	Primitive::Unused,																		 // case 231:
	Primitive::Unused,																		 // case 232:
	Primitive::Unused,																		 // case 233:
	Primitive::Unused,																		 // case 234:
	Primitive::Unused,																		 // case 235:
	Primitive::Unused,																		 // case 236:
	Primitive::Unused,																		 // case 237:
	Primitive::Unused,																		 // case 238:
	Primitive::Unused,																		 // case 239:
	Primitive::Unused,																		 // case 240:
	Primitive::Unused,																		 // case 241:
	Primitive::Unused,																		 // case 242:
	Primitive::Unused,																		 // case 243:
	Primitive::Unused,																		 // case 244:
	Primitive::Unused,																		 // case 245:
	Primitive::Unused,																		 // case 246:
	Primitive::Unused,																		 // case 247:
	Primitive::Unused,																		 // case 248:
	Primitive::Unused,																		 // case 249:
	Primitive::Unused,																		 // case 250:
	Primitive::Unused,																		 // case 251:
	Primitive::Unused,																		 // case 252:
	Primitive::Unused,																		 // case 253:
	Primitive::Unused,																		 // case 254:
	Primitive::Unused,																		 // case 255:
};
