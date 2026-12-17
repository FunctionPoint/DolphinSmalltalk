#pragma once

// Bytecodes.h: Dolphin's instruction set, shared by the VM and the compiler.
// OpCode names every instruction: the single-byte ones (many in runs of short
// forms that carry an index in the opcode, each run as long as its Num...
// constant), then the two-, three- and multi-byte ones, which start at the
// First... boundaries. Also here: the limits of the instructions' operands
// (jump offsets, send argument counts and literal indices, outer temporary
// depths), the layout of a block copy's extension bytes, LengthOfByteCode, and
// the isX/indexOfX helpers that decode the short forms. The interpreter
// executes them (InterpreterBytecodeLoop.cpp), the compiler generates them
// (Compiler\Bytecode.h) and both disassemble them (BytecodeDisassembler.h).

#include "EnumHelpers.h"

#include <cstdint>

///////////////////////
// Instruction Set

static constexpr unsigned NumShortPushInstVars = 16;
static constexpr unsigned NumShortPushTemps = 8;
static constexpr unsigned NumPushContextTemps = 2;
static constexpr unsigned NumPushOuterTemps = 2;
static constexpr unsigned NumShortPushConsts = 16;
static constexpr unsigned NumShortPushStatics = 12;
static constexpr unsigned NumShortPushSelfAndTemps = 4;
static constexpr unsigned NumShortStoreTemps = 4;
static constexpr unsigned NumPopStoreContextTemps = 2;
static constexpr unsigned NumPopStoreOuterTemps = 2;
static constexpr unsigned NumShortPopStoreInstVars = 8;
static constexpr unsigned NumShortPopStoreTemps = 8;
static constexpr unsigned NumShortJumps = 8;
static constexpr unsigned NumShortJumpsIfFalse = 8;
static constexpr unsigned NumArithmeticSelectors = 16;
static constexpr unsigned NumCommonSelectors = 16;
static constexpr unsigned NumSpecialSelectors = NumArithmeticSelectors + NumCommonSelectors;
static constexpr unsigned NumShortSendsWithNoArgs = 13;
static constexpr unsigned NumShortSendSelfWithNoArgs = 5;
static constexpr unsigned NumShortSendsWith1Arg = 14;
static constexpr unsigned NumShortSendsWith2Args = 8;
static constexpr unsigned NumShortPopPushTemps = 2;

// N.B. These sizes are offsets from the instruction FOLLOWING the jump (the IP is assumed to
// have advanced to the next instruction by the time the offset is added to IP)
static constexpr int MaxBackwardsLongJump = INT16_MIN;
static constexpr int MaxForwardsLongJump = INT16_MAX;
static constexpr int MaxBackwardsNearJump = INT8_MIN;
static constexpr int MaxForwardsNearJump = INT8_MAX;

static constexpr unsigned FirstSingleByteInstruction = 0;
static constexpr unsigned FirstDoubleByteInstruction = 204;
static constexpr unsigned FirstTripleByteInstruction = 234;
static constexpr unsigned FirstMultiByteInstruction = 252;

enum class OpCode : uint8_t {

	Break = FirstSingleByteInstruction,
	ShortPushInstVar,
	ShortPushTemp = ShortPushInstVar + NumShortPushInstVars,
	ShortPushContextTemp = ShortPushTemp + NumShortPushTemps,
	ShortPushOuterTemp = ShortPushContextTemp + NumPushContextTemps,
	ShortPushConst = ShortPushOuterTemp + NumPushOuterTemps,
	ShortPushStatic = ShortPushConst + NumShortPushConsts,

	// Push pseudo variable
	ShortPushSelf = ShortPushStatic + NumShortPushStatics,
	ShortPushTrue,
	ShortPushFalse,
	ShortPushNil,

	// Short push immediates
	ShortPushMinusOne,
	ShortPushZero,
	ShortPushOne,
	ShortPushTwo,
	ShortPushSelfAndTemp,

	ShortStoreTemp = ShortPushSelfAndTemp + NumShortPushSelfAndTemps,
	ShortPopPushTemp = ShortStoreTemp + NumShortStoreTemps,
	PopPushSelf = ShortPopPushTemp + NumShortPopPushTemps,
	PopDup,
	PopStoreContextTemp,
	ShortPopStoreOuterTemp = PopStoreContextTemp + NumPopStoreContextTemps,
	ShortPopStoreInstVar = ShortPopStoreOuterTemp + NumPopStoreOuterTemps,
	ShortPopStoreTemp = ShortPopStoreInstVar + NumShortPopStoreInstVars,

	PopStackTop = ShortPopStoreTemp + NumShortPopStoreTemps,
	IncrementStackTop, // push 1; send #+
	DecrementStackTop, // push 1; send #-
	DuplicateStackTop,

	ReturnSelf,
	ReturnTrue,
	ReturnFalse,
	ReturnNil,

	ReturnMessageStackTop,
	ReturnBlockStackTop,
	FarReturn,
	PopReturnSelf,

	Nop,

	ShortJump,
	ShortJumpIfFalse = ShortJump + NumShortJumps,

	ShortSpecialSend = ShortJumpIfFalse + NumShortJumpsIfFalse,
	SendArithmeticAdd = ShortSpecialSend,
	SendArithmeticSub,
	SendArithmeticLt,
	SendArithmeticGt,
	SendArithmeticLe,
	SendArithmeticGe,
	SendArithmeticEq,
	SendArithmeticNe,
	SendArithmeticMul,
	SendArithmeticDivide,
	SendArithmeticMod,
	SendArithmeticBitShift,
	SendArithmeticDiv,
	SendArithmeticBitAnd,
	SendArithmeticBitOr,

	SpecialSendIdentical,
	SpecialSendValue0,
	SpecialSendValue1,
	SpecialSendClass,
	SpecialSendSize,
	SpecialSendNew,
	SpecialSendNew1,
	SpecialSendAt,
	SpecialSendAtPut,
	SpecialSendValue2,
	SpecialSendBasicNew,
	SpecialSendBasicClass,
	SpecialSendBasicSize,
	SpecialSendBasicAt,
	SpecialSendBasicAtPut,
	SpecialSendIsNil,
	SpecialSendNotNil,

	ShortSendWithNoArgs = ShortSpecialSend + NumSpecialSelectors,
	ShortSendSelfWithNoArgs = ShortSendWithNoArgs + NumShortSendsWithNoArgs,
	ShortSendWith1Arg = ShortSendSelfWithNoArgs + NumShortSendSelfWithNoArgs,
	ShortSendWith2Args = ShortSendWith1Arg + NumShortSendsWith1Arg,

	IsZero = ShortSendWith2Args + NumShortSendsWith2Args,
	PushActiveFrame,

	ShortSpecialSendEx,
	SpecialSendNotIdentical = ShortSpecialSendEx,
	SpecialSendNot,

	// Some unused space before double byte instructions...
	UnusedShortSend202,
	UnusedShortSend203,

	PushInstVar = FirstDoubleByteInstruction,
	PushTemp,
	PushConst,
	PushStatic,

	StoreInstVar,
	StoreTemp,
	StoreStatic,

	PopStoreInstVar,
	PopStoreTemp,
	PopStoreStatic,

	PushImmediate,
	PushChar,
	Send,
	Supersend,
	SpecialSend, // Not implemented yet
	NearJump,
	NearJumpIfTrue,
	NearJumpIfFalse,
	NearJumpIfNil,
	NearJumpIfNotNil,
	ReservedJump224,
	ReservedJump225,
	SendTempWithNoArgs,
	PushSelfAndTemp,
	PushOuterTemp,
	StoreOuterTemp,
	PopStoreOuterTemp,
	SendSelfWithNoArgs,
	PopSendSelfNoArgs,
	PushTempPair,

	LongPushConst = FirstTripleByteInstruction,
	LongPushStatic,
	LongStoreStatic,
	_unusedTripleByte237,
	LongPushImmediate,
	LongSend,
	LongSupersend,
	LongJump,
	LongJumpIfTrue,
	LongJumpIfFalse,
	LongJumpIfNil,
	LongJumpIfNotNil,
	LongPushOuterTemp,
	LongStoreOuterTemp,
	IncrementTemp,
	IncrementPushTemp,
	DecrementTemp,
	DecrementPushTemp,

	BlockCopy = FirstMultiByteInstruction,
	ExLongSend,
	ExLongSupersend,
	ExLongPushImmediate
};

ENABLE_INT_OPERATORS( OpCode )

static constexpr unsigned FirstShortPush = static_cast<unsigned>( OpCode::ShortPushInstVar );
static constexpr unsigned LastShortPush = static_cast<unsigned>( OpCode::ShortPushStatic ) + NumShortPushStatics - 1;
static constexpr unsigned FirstPseudoPush = static_cast<unsigned>( OpCode::ShortPushSelf );
static constexpr unsigned LastPseudoPush = static_cast<unsigned>( OpCode::ShortPushNil );
static constexpr unsigned LastPush = static_cast<unsigned>( OpCode::ShortPushSelfAndTemp ) + NumShortPushSelfAndTemps - 1;
static constexpr unsigned LastShortJump = static_cast<unsigned>( OpCode::ShortJump ) + NumShortJumps - 1;
static constexpr unsigned LastShortSend = static_cast<unsigned>( OpCode::ShortSendWith2Args ) + NumShortSendsWith2Args - 1;
static constexpr unsigned NumExSpecialSends = 4;
static constexpr unsigned FirstExtendedStore = static_cast<unsigned>( OpCode::StoreInstVar );
static constexpr unsigned LastExtendedStore = static_cast<unsigned>( OpCode::StoreStatic );
static constexpr unsigned FirstPopStore = static_cast<unsigned>( OpCode::PopStoreInstVar );
static constexpr unsigned LastPopStore = static_cast<unsigned>( OpCode::PopStoreStatic );

// Offsets for Push and ReturnFromMessage
// These are deliberately reordered from Blue Book to provide most opportunity for packing
// 4 byte code methods into a SmallInteger (which can be done if the first byte is odd).
// Since push receiver is very often the first byte of a short method, the BBB byte code of 112
// is reassigned to 115 (push nil if very infrequently used at the start of a method)
// enum PseudoVars { Nil, True, False, Receiver, NumPseudoVars };
// enum SpecialPushes { MinusOne=NumPseudoVars, Zero, One, Two, NumSpecialPushes };

#define MAX_FOR_BITS( n ) ( ( 1 << ( n ) ) - 1 )

// Consts for Single extended send instructions
static constexpr unsigned SendXArgCountBits = 3;
static constexpr unsigned SendXMaxArgs = MAX_FOR_BITS( SendXArgCountBits );
static constexpr unsigned SendXLiteralBits = 8 - SendXArgCountBits;
static constexpr unsigned SendXMaxLiteral = MAX_FOR_BITS( SendXLiteralBits );

// Consts for double extended send instructions
static constexpr unsigned Send2XArgCountBits = 8;
static constexpr unsigned Send2XMaxArgs = MAX_FOR_BITS( Send2XArgCountBits );
static constexpr unsigned Send2XLiteralBits = 8;
static constexpr unsigned Send2XMaxLiteral = MAX_FOR_BITS( Send2XLiteralBits );

static constexpr unsigned Send3XArgCountBits = 8;
static constexpr unsigned Send3XMaxArgs = MAX_FOR_BITS( Send3XArgCountBits );
static constexpr unsigned Send3XLiteralBits = 16;
static constexpr unsigned Send3XMaxLiteral = MAX_FOR_BITS( Send3XLiteralBits );

static constexpr unsigned OuterTempIndexBits = 5;
static constexpr unsigned OuterTempMaxIndex = MAX_FOR_BITS( OuterTempIndexBits );
static constexpr unsigned OuterTempDepthBits = 3;
static constexpr unsigned OuterTempMaxDepth = MAX_FOR_BITS( OuterTempDepthBits );

struct BlockCopyExtension {
	uint8_t argCount;
	uint8_t stackTempsCount;
	uint8_t needsOuter : 1;
	uint8_t envTempsCount : 7;
	uint8_t needsSelf : 1;
	uint8_t copiedValuesCount : 7;
};

static constexpr unsigned ExLongPushImmediateInstructionSize = 5;
static constexpr unsigned BlockCopyInstructionSize = 7;

// The length in bytes of an instruction
unsigned LengthOfByteCode( OpCode opCode );

// Decoding the short forms: whether an opcode is one of a run, and which one
bool IsShortPushInstVar( OpCode code );
uint8_t IndexOfShortPushInstVar( OpCode code );
bool IsShortPushTemp( OpCode code );
uint8_t IndexOfShortPushTemp( OpCode code );
bool IsShortPushConst( OpCode code );
uint8_t IndexOfShortPushConst( OpCode code );
bool IsShortPushStatic( OpCode code );
uint8_t IndexOfShortPushStatic( OpCode code );
bool IsShortPopStoreTemp( OpCode code );
uint8_t IndexOfShortPopStoreTemp( OpCode code );
bool IsShortStoreTemp( OpCode code );
uint8_t IndexOfShortStoreTemp( OpCode code );
bool IsShortSendWithNoArgs( OpCode code );
uint8_t IndexOfShortSendNoArgs( OpCode code );
bool IsShortJump( OpCode code );
int8_t OffsetOfShortJump( OpCode code );
bool IsShortJumpIfFalse( OpCode code );
int8_t OffsetOfShortJumpIfFalse( OpCode code );
bool IsPseudoReturn( OpCode code );
uint8_t IndexOfPseudoReturn( OpCode code );

bool IsReturn( OpCode code );
bool IsShortSend( OpCode code );
