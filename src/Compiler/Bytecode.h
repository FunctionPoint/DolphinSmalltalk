#pragma once

// Bytecode.h: the compiler's working form of a method's bytecodes. Each byte
// of the method being compiled is a Bytecode: an instruction (an OpCode from
// Interpreter\Bytecodes.h, the VM's instruction set) or an operand, with what
// the compiler knows about it while it generates and optimises the code: the
// lexical scope it belongs to, the jump target or temporary variable it refers
// to, and how many jumps land on it. Bytecodes is the method's sequence of
// them, indexed by instruction position (ip_t). Used by the compiler only
// (Compiler.h, LexicalScope.h).

#include "Bytecodes.h"
#include "EnumHelpers.h"

class LexicalScope;
class TempVarRef;

// Instruction pointer

enum class ip_t : intptr_t {
	npos = -1,
	zero,
	one,
	two,
	three
};

ENABLE_INT_OPERATORS( ip_t )

// One byte of the method being compiled: an instruction or data, with what the compiler knows about it
class Bytecode
{
public:
	enum class Flags : uint8_t {
		IsOpCode = 0x00,
		IsData = 0x01,
		IsJump = 0x02
	};

	uint8_t m_byte;
	Flags m_flags;
	uint16_t m_jumpsTo; // count of the number of other byte codes using this as a jump target

	union {
		ip_t m_target; // Jump target location. Max jump is +/-32K, but this is checked only when the jump instruction is fixed up
		TempVarRef* m_pVarRef;
	};

	LexicalScope* m_pScope;

	bool IsInstruction( OpCode b ) const
	{
		return IsOpCode() && Opcode() == b;
	};

	bool IsData() const;

	void MakeData();

	// A byte code is either instruction or data, not both
	bool IsOpCode() const
	{
		return !IsData();
	}

	void MakeOpCode( OpCode b, LexicalScope* pScope )
	{
		_ASSERTE( pScope != nullptr );
		SetOpcode( b );
		MakeNonData();
		m_pScope = pScope;
	}

	void MakeNop( LexicalScope* pScope )
	{
		MakeOpCode( OpCode::Nop, pScope );
	}

	bool IsJumpSource() const;

	void MakeNonData();
	void MakeNonJump();
	void MakeJump();
	void MakeJumpTo( ip_t pos )
	{
		m_target = pos;
		MakeJump();
	}

	__forceinline bool IsJumpTarget() const
	{
		return m_jumpsTo > 0;
	}

	void AddJumpTo()
	{
		_ASSERTE( IsOpCode() );
		m_jumpsTo++;
		_ASSERTE( m_jumpsTo < 256 );
	}

	void RemoveJumpTo()
	{
		_ASSERTE( IsOpCode() && m_jumpsTo > 0 );
		m_jumpsTo--;
	}

	__forceinline size_t InstructionLength() const
	{
		_ASSERTE( IsOpCode() );
		return LengthOfByteCode( static_cast<OpCode>( m_byte ) );
	}

	Bytecode( uint8_t b = 0, Flags f = Flags::IsOpCode, LexicalScope* s = nullptr ) : m_pVarRef( nullptr ), m_jumpsTo( 0 ), m_byte( b ), m_flags( f ), m_pScope( s )
	{
	}

	OpCode Opcode() const
	{
		_ASSERTE( IsOpCode() );
		return static_cast<OpCode>( m_byte );
	}
	void SetOpcode( OpCode opcode )
	{
		m_byte = static_cast<uint8_t>( opcode );
	}

	bool IsBreak() const
	{
		return Opcode() == OpCode::Break;
	}

	bool IsShortPushConst() const
	{
		return ::IsShortPushConst( Opcode() );
	}

	bool IsShortPushStatic() const
	{
		return ::IsShortPushStatic( Opcode() );
	}

	bool IsShortPushTemp() const
	{
		return ::IsShortPushTemp( Opcode() );
	}

	bool IsPushTemp() const
	{
		return Opcode() == OpCode::PushTemp || IsShortPushTemp();
	}

	bool IsShortPopStoreInstVar() const
	{
		return Opcode() >= OpCode::ShortPopStoreInstVar && Opcode() < OpCode::ShortPopStoreInstVar + NumShortPopStoreInstVars;
	}

	bool IsShortPopStoreContextTemp() const
	{
		return Opcode() >= OpCode::PopStoreContextTemp && Opcode() < OpCode::PopStoreContextTemp + NumPopStoreContextTemps;
	}

	bool IsShortPopStoreOuterTemp() const
	{
		return Opcode() >= OpCode::ShortPopStoreOuterTemp && Opcode() < OpCode::ShortPopStoreOuterTemp + NumPopStoreOuterTemps;
	}

	bool IsShortPopStore() const
	{
		return IsShortPopStoreContextTemp() || IsShortPopStoreOuterTemp() || IsShortPopStoreInstVar() || IsShortPopStoreTemp();
	}

	uint8_t IndexOfShortPushConst() const
	{
		return ::IndexOfShortPushConst( Opcode() );
	}

	uint8_t IndexOfShortPushStatic() const
	{
		return ::IndexOfShortPushStatic( Opcode() );
	}

	uint8_t IndexOfShortPushTemp() const
	{
		return ::IndexOfShortPushTemp( Opcode() );
	}

	bool IsPseudoReturn() const
	{
		return ::IsPseudoReturn( Opcode() );
	}

	bool IsPseudoPush() const
	{
		return m_byte >= FirstPseudoPush && m_byte <= LastPseudoPush;
	}

	bool IsShortPushInstVar() const
	{
		return ::IsShortPushInstVar( Opcode() );
	}

	bool IsShortPopStoreTemp() const
	{
		return ::IsShortPopStoreTemp( Opcode() );
	}

	uint8_t IndexOfShortPopStoreTemp() const
	{
		return ::IndexOfShortPopStoreTemp( Opcode() );
	}

	bool IsShortStoreTemp() const
	{
		return ::IsShortStoreTemp( Opcode() );
	}

	uint8_t IndexOfShortStoreTemp() const
	{
		return ::IndexOfShortStoreTemp( Opcode() );
	}

	bool IsShortSendWithNoArgs() const
	{
		return Opcode() >= OpCode::ShortSendWithNoArgs && Opcode() < OpCode::ShortSendWithNoArgs + NumShortSendsWithNoArgs;
	}

	uint8_t IndexOfShortSendNoArgs() const
	{
		_ASSERTE( IsShortSendWithNoArgs() );
		return static_cast<uint8_t>( Opcode() - OpCode::ShortSendWithNoArgs );
	}

	bool IsShortPushImmediate() const
	{
		return Opcode() >= OpCode::ShortPushMinusOne && Opcode() <= OpCode::ShortPushTwo;
	}

	uint8_t IndexOfPushInstVar() const
	{
		return ::IndexOfShortPushInstVar( Opcode() );
	}

	bool IsShortPush() const
	{
		return m_byte >= FirstShortPush &&
			   m_byte <= LastPush; // Note that this includes pseudo pushes and push 0, 1, etc
	}

	bool IsExtendedPush() const
	{
		return ( Opcode() >= OpCode::PushInstVar && m_byte < FirstExtendedStore ) ||
			   Opcode() == OpCode::PushOuterTemp ||
			   Opcode() == OpCode::PushImmediate ||
			   Opcode() == OpCode::PushChar;
	}

	bool IsDoubleExtendedPush() const
	{
		return Opcode() == OpCode::LongPushOuterTemp ||
			   Opcode() == OpCode::LongPushConst ||
			   Opcode() == OpCode::LongPushStatic ||
			   Opcode() == OpCode::LongPushImmediate;
	}

	bool IsPush() const
	{
		return IsShortPush() || IsExtendedPush() || IsDoubleExtendedPush() || Opcode() == OpCode::ExLongPushImmediate;
	}

	bool IsExtendedStore() const
	{
		return ( m_byte >= FirstExtendedStore && m_byte <= LastExtendedStore ) || ( Opcode() == OpCode::StoreOuterTemp );
	}

	bool IsExtendedPopStore() const
	{
		return ( m_byte >= FirstPopStore && m_byte <= LastPopStore ) || ( Opcode() == OpCode::PopStoreOuterTemp );
	}

	bool IsStoreTemp() const
	{
		return Opcode() == OpCode::StoreTemp || Opcode() == OpCode::StoreOuterTemp || IsShortStoreTemp();
	}

	bool IsStoreStackTemp() const
	{
		return Opcode() == OpCode::StoreTemp || IsShortStoreTemp();
	}

	bool IsShortJump() const
	{
		return Opcode() >= OpCode::ShortJump && m_byte <= LastShortJump;
	}

	bool IsLongJump() const
	{
		return Opcode() == OpCode::LongJump;
	}

	bool IsNearJump() const
	{
		return Opcode() == OpCode::NearJump;
	}

	bool IsUnconditionalJump() const
	{
		// Faster to test for long jump first, as this is mainly used by the optimizer
		// which always works on long jumps
		return IsLongJump() || IsNearJump() || IsShortJump();
	}

	bool IsShortJumpIfFalse() const
	{
		return Opcode() >= OpCode::ShortJumpIfFalse && Opcode() < OpCode::ShortJumpIfFalse + NumShortJumpsIfFalse;
	}

	bool IsJumpIfFalse() const
	{
		return IsShortJumpIfFalse() ||
			   Opcode() == OpCode::NearJumpIfFalse ||
			   Opcode() == OpCode::LongJumpIfFalse;
	}

	bool IsJumpIfTrue() const
	{
		return Opcode() == OpCode::NearJumpIfTrue || Opcode() == OpCode::LongJumpIfTrue;
	}

	bool IsJumpIfNil() const
	{
		return Opcode() == OpCode::NearJumpIfNil || Opcode() == OpCode::LongJumpIfNil;
	}

	bool IsJumpIfNotNil() const
	{
		return Opcode() == OpCode::NearJumpIfNotNil || Opcode() == OpCode::LongJumpIfNotNil;
	}

	bool IsConditionalJump() const
	{
		return IsJumpIfFalse() ||
			   IsJumpIfTrue() ||
			   IsJumpIfNil() ||
			   IsJumpIfNotNil();
	}

	bool IsJumpInstruction() const
	{
		return IsUnconditionalJump() ||
			   IsJumpIfFalse() ||
			   IsJumpIfTrue() ||
			   IsJumpIfNil() ||
			   IsJumpIfNotNil() ||
			   Opcode() == OpCode::BlockCopy;
	}

	bool IsLongConditionalJump() const
	{
		return Opcode() == OpCode::LongJumpIfTrue ||
			   Opcode() == OpCode::LongJumpIfFalse ||
			   Opcode() == OpCode::LongJumpIfNil ||
			   Opcode() == OpCode::LongJumpIfNotNil;
	}

	bool IsReturn() const
	{
		return ::IsReturn( Opcode() );
	}

	bool IsReturnStackTop() const
	{
		return Opcode() == OpCode::ReturnMessageStackTop || Opcode() == OpCode::ReturnBlockStackTop;
	}

	bool IsMethodReturn() const
	{
		return Opcode() != OpCode::ReturnBlockStackTop && IsReturn();
	}

	bool IsShortSend() const
	{
		return ::IsShortSend( Opcode() );
	}

	bool IsSend() const
	{
		return IsShortSend() || Opcode() == OpCode::Send || Opcode() == OpCode::Supersend || Opcode() == OpCode::SpecialSend || Opcode() == OpCode::SendTempWithNoArgs || Opcode() == OpCode::SendSelfWithNoArgs || Opcode() == OpCode::PopSendSelfNoArgs || Opcode() == OpCode::LongSend || Opcode() == OpCode::LongSupersend || Opcode() == OpCode::ExLongSend || Opcode() == OpCode::ExLongSupersend;
	}

	bool IsStore() const
	{
		return IsShortStoreTemp() || IsShortPopStore() || IsExtendedStore() || IsExtendedPopStore() || Opcode() == OpCode::LongStoreStatic || Opcode() == OpCode::LongStoreOuterTemp;
	}
};

ENABLE_BITMASK_OPERATORS( Bytecode::Flags )

inline bool Bytecode::IsData() const
{
	return !!( m_flags & Flags::IsData );
}

inline void Bytecode::MakeData()
{
	m_flags = m_flags | Flags::IsData;
	m_pScope = nullptr;
}

inline bool Bytecode::IsJumpSource() const
{
	return !!( m_flags & Flags::IsJump );
}

inline void Bytecode::MakeNonData()
{
	m_flags = m_flags & ~Flags::IsData;
}
inline void Bytecode::MakeNonJump()
{
	m_flags = m_flags & ~Flags::IsJump;
}
inline void Bytecode::MakeJump()
{
	m_flags = m_flags | Flags::IsJump;
}

class Bytecodes : public std::vector<Bytecode>
{
public:
	Bytecode& operator[]( const ip_t ip )
	{
		size_t pos = static_cast<size_t>( ip );
		_ASSERTE( pos < size() );
		return at( pos );
	}

	const Bytecode& operator[]( const ip_t ip ) const
	{
		size_t pos = static_cast<size_t>( ip );
		_ASSERTE( pos < size() );
		return at( pos );
	}
};

inline bool IsPushInstVarX( OpCode b1, uint8_t /*b2*/ )
{
	return b1 == OpCode::PushInstVar;
}
