// CompilerDisassembly.cpp: Compiler::Disassemble, the Debug-only listing of the
// method just compiled. BytecodeDisassembler decodes each instruction, and
// this adds what only the compiler knows: each instruction's lexical scope,
// the nesting of blocks, and a mark (`) where it has a text map entry.

#include "pch.h"
#include "Environment.h"
#include "VmApi.h"
#include "Compiler.h"
#include "BytecodeDisassembler.h"
#include "TraceStream.h"

namespace {
	// The stream Compiler::Disassemble() writes to: the debugger output
	tracestream debugStream;

	// The compiler's method as the disassembler reads it
	class CompilerBytecodeSource : public BytecodeSource
	{
	public:
		explicit CompilerBytecodeSource( Compiler& compiler ) : m_compiler( compiler )
		{
		}

		uint8_t GetBytecode( size_t ip ) const override
		{
			return m_compiler.GetBytecode( static_cast<ip_t>( ip ) );
		}

		std::string GetInstVar( size_t index ) override
		{
			return ToString( m_compiler.GetInstVar( index ) );
		}

		std::wstring GetLiteralAsString( size_t index ) override
		{
			return m_compiler.GetLiteralAsString( index );
		}

		std::string GetSpecialSelector( size_t index ) override
		{
			return ToString( m_compiler.GetSpecialSelector( index ) );
		}

	private:
		static std::string ToString( const std::u8string& str )
		{
			return std::string( reinterpret_cast<const char*>( str.data() ), str.size() );
		}

		Compiler& m_compiler;
	};
}

void Compiler::Disassemble()
{
	tracelock lock( debugStream );
	debugStream << std::noshowbase << std::nouppercase << std::setfill( L' ' );
	Disassemble( debugStream );
}

void Compiler::Disassemble( std::wostream& stream )
{
	unsigned maxDepth = 0;
	for( size_t i = 0; i < m_allScopes.size(); i++ ) {
		unsigned depth = m_allScopes[ i ]->LogicalDepth();
		if( depth > maxDepth )
			maxDepth = depth;
	}

	LexicalScope* currentScope = m_allScopes[ 0 ];
	unsigned currentDepth = 0;
	stream << std::endl;
	ip_t ip = ip_t::zero;
	const ip_t last = LastIp();
	CompilerBytecodeSource source( *this );
	BytecodeDisassembler disassembler( source );
	while( ip <= LastIp() ) {
		disassembler.EmitIp( static_cast<size_t>( ip ), stream );
		size_t len = disassembler.EmitRawBytes( static_cast<size_t>( ip ), stream );

		// Scope changing, and getting deeper?
		LexicalScope* newScope = m_bytecodes[ ip ].m_pScope;
		stream << newScope << L' ';

		char padChar = ' ';
		// If new nested scope, want to print opening bracket
		if( currentScope != newScope ) {
			unsigned newDepth = newScope->LogicalDepth();
			if( !( newDepth < currentDepth ) )
				padChar = '-';
			currentScope = m_bytecodes[ ip ].m_pScope;
			currentDepth = newDepth;
		}

		// If next is in outer scope, want to print closing bracket now
		bool lastInstr = ip + len > last;
		unsigned nextDepth = lastInstr ? 0 : m_bytecodes[ ip + len ].m_pScope->LogicalDepth();

		// If not on last bytecode, and scope will change, close the bracket
		if( nextDepth < currentDepth )
			padChar = '-';

		unsigned j;
		for( j = 0; j < currentDepth; j++ )
			stream << L"|";
		for( ; j <= maxDepth; j++ )
			stream << padChar;

		const TextMapList::iterator it = FindTextMapEntry( ip );
		if( it != m_textMaps.end() )
			stream << L'`';
		else
			stream << L' ';

		disassembler.EmitDecodedInstructionAt( static_cast<size_t>( ip ), stream );
		ip += len;
	}
	stream << std::endl;
}

uint8_t Compiler::GetBytecode( ip_t ip ) const
{
	return m_bytecodes[ ip ].m_byte;
}

std::wstring Compiler::GetLiteralAsString( size_t index )
{
	return DebugPrintString( m_literalFrame[ index ] );
}

std::u8string Compiler::GetInstVar( size_t index )
{
	return m_instVars[ index ];
}

std::u8string Compiler::GetSpecialSelector( size_t index )
{
	return GetString( VmApi::SpecialSelector( index ) );
}

std::wstring Compiler::DebugPrintString( Oop oop )
{
	return VmApi::DebugPrintString( oop );
}

