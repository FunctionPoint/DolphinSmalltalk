// Bytecodes.cpp: the helpers that decode the instruction set, shared by the VM
// and the compiler (Bytecodes.h)

#include "pch.h"
#include "Bytecodes.h"

#include <crtdbg.h>

unsigned LengthOfByteCode( OpCode opCode )
{
	return static_cast<unsigned>( opCode ) < FirstDoubleByteInstruction
			   ? 1
		   : static_cast<unsigned>( opCode ) < FirstTripleByteInstruction
			   ? 2
		   : static_cast<unsigned>( opCode ) < FirstMultiByteInstruction
			   ? 3
		   : opCode == OpCode::BlockCopy
			   ? BlockCopyInstructionSize
		   : opCode == OpCode::ExLongPushImmediate
			   ? ExLongPushImmediateInstructionSize
			   : 4;
}

bool IsShortPushInstVar( OpCode code )
{
	return code >= OpCode::ShortPushInstVar && code < OpCode::ShortPushInstVar + NumShortPushInstVars;
}

uint8_t IndexOfShortPushInstVar( OpCode code )
{
	_ASSERTE( IsShortPushInstVar( code ) );
	return static_cast<uint8_t>( code - OpCode::ShortPushInstVar );
}

bool IsShortPushTemp( OpCode code )
{
	return code >= OpCode::ShortPushTemp && code < OpCode::ShortPushTemp + NumShortPushTemps;
}

uint8_t IndexOfShortPushTemp( OpCode code )
{
	_ASSERTE( IsShortPushTemp( code ) );
	return static_cast<uint8_t>( code - OpCode::ShortPushTemp );
}

bool IsShortPushConst( OpCode code )
{
	return code >= OpCode::ShortPushConst && code < OpCode::ShortPushConst + NumShortPushConsts;
}

uint8_t IndexOfShortPushConst( OpCode code )
{
	_ASSERTE( IsShortPushConst( code ) );
	return static_cast<uint8_t>( code - OpCode::ShortPushConst );
}

bool IsShortPushStatic( OpCode code )
{
	return code >= OpCode::ShortPushStatic && code < OpCode::ShortPushStatic + NumShortPushStatics;
}

uint8_t IndexOfShortPushStatic( OpCode code )
{
	_ASSERTE( IsShortPushStatic( code ) );
	return static_cast<uint8_t>( code - OpCode::ShortPushStatic );
}

bool IsShortPopStoreTemp( OpCode code )
{
	return code >= OpCode::ShortPopStoreTemp && code < OpCode::ShortPopStoreTemp + NumShortPopStoreTemps;
}

uint8_t IndexOfShortPopStoreTemp( OpCode code )
{
	_ASSERTE( IsShortPopStoreTemp( code ) );
	return static_cast<uint8_t>( code - OpCode::ShortPopStoreTemp );
}

bool IsShortStoreTemp( OpCode code )
{
	return code >= OpCode::ShortStoreTemp && code < OpCode::ShortStoreTemp + NumShortStoreTemps;
}

uint8_t IndexOfShortStoreTemp( OpCode code )
{
	_ASSERTE( IsShortStoreTemp( code ) );
	return static_cast<uint8_t>( code - OpCode::ShortStoreTemp );
}

bool IsShortSendWithNoArgs( OpCode code )
{
	return code >= OpCode::ShortSendWithNoArgs && code < OpCode::ShortSendWithNoArgs + NumShortSendsWithNoArgs;
}

uint8_t IndexOfShortSendNoArgs( OpCode code )
{
	_ASSERTE( IsShortSendWithNoArgs( code ) );
	return static_cast<uint8_t>( code - OpCode::ShortSendWithNoArgs );
}

bool IsShortJump( OpCode code )
{
	return code >= OpCode::ShortJump && code < OpCode::ShortJump + NumShortJumps;
}

int8_t OffsetOfShortJump( OpCode code )
{
	_ASSERTE( IsShortJump( code ) );
	return static_cast<uint8_t>( code - OpCode::ShortJump );
}

bool IsShortJumpIfFalse( OpCode code )
{
	return code >= OpCode::ShortJumpIfFalse && code < OpCode::ShortJumpIfFalse + NumShortJumpsIfFalse;
}

int8_t OffsetOfShortJumpIfFalse( OpCode code )
{
	_ASSERTE( IsShortJumpIfFalse( code ) );
	return static_cast<uint8_t>( code - OpCode::ShortJumpIfFalse );
}

bool IsPseudoReturn( OpCode code )
{
	return code >= OpCode::ReturnSelf && code <= OpCode::ReturnNil;
}

uint8_t IndexOfPseudoReturn( OpCode code )
{
	_ASSERTE( IsPseudoReturn( code ) );
	return static_cast<uint8_t>( code - OpCode::ReturnSelf );
}

bool IsReturn( OpCode code )
{
	return code >= OpCode::ReturnSelf && code <= OpCode::PopReturnSelf;
}

bool IsShortSend( OpCode code )
{
	return ( code >= OpCode::ShortSpecialSend && static_cast<uint8_t>( code ) <= LastShortSend ) || ( code >= OpCode::ShortSpecialSendEx && code < OpCode::ShortSpecialSendEx + NumExSpecialSends );
}
