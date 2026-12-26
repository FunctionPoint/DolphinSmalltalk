// ExecutionTrace.cpp: the Debug VM's execution trace (class ExecutionTrace,
// ExecutionTrace.h), and the ExecutionTrace export that sets its level.

#include "pch.h"
#include "Ist.h"

#ifdef _DEBUG

#include "ExecutionTrace.h"
#include "Interpreter.h"
#include "MemoryChecker.h"
#include "Diagnostics.h"
#include "StMethod.h"
#include "StProcess.h"
#include "ObjectPrinter.h"

using namespace St;

int ExecutionTrace::m_level = 0;
bool ExecutionTrace::m_isCounting = false;
size_t ExecutionTrace::m_bytecodeCounts[ 256 ] = {};
size_t ExecutionTrace::m_bytecodePairCounts[ 256 * 256 ] = {};
size_t ExecutionTrace::m_primitiveCounts[ 256 ] = {};
unsigned ExecutionTrace::m_lastBytecode = 0;

int ExecutionTrace::Level()
{
	return m_level;
}

int ExecutionTrace::SetLevel( int level )
{
	int previous = m_level;
	m_level = level;
	return previous;
}

bool ExecutionTrace::IsCounting()
{
	return m_isCounting;
}

void ExecutionTrace::CheckStack( Registers& registers )
{
	if( abs( m_level ) > 3 ) {
		ProcessOte* oteActive = registers.m_oteActiveProcess;
		size_t size = oteActive->Size();
		registers.ResizeProcess();
		MemoryChecker::CheckReferences();
		oteActive->SetSize( size );
	}
}

void ExecutionTrace::ReturnedToMethod( const Registers& registers )
{
	tracelock lock( Trace() );
	Trace()
		<< std::endl
		<< L"** Returned to Method: " << *registers.m_pMethod << std::endl;
}

void ExecutionTrace::MethodActivated( const Registers& registers )
{
	tracelock lock( Trace() );
	Trace()
		<< std::endl
		<< L"** Method activated: " << registers.m_pActiveFrame->m_method << std::endl;
	if( m_level > 1 ) {
		Diagnostics::DecodeMethod( registers.m_pMethod, NULL );
		Trace() << std::endl;
	}
}

void ExecutionTrace::Instruction( Registers& registers, uint8_t* ip, Oop* sp )
{
	// The registers hold ip and sp only while the instruction is traced, so
	// that the trace doesn't hide bugs by updating them
	uint8_t* oldIp = registers.m_instructionPointer;
	Oop* oldSp = registers.m_stackPointer;
	registers.m_stackPointer = sp;
	registers.m_instructionPointer = ip;

	if( abs( m_level ) > 3 )
		CheckStack( registers );

	if( m_level > 0 ) {
		tracelock lock( Trace() );
		Diagnostics::DumpStackEntry( sp, registers.m_pActiveProcess, Trace() );
		CompiledMethod* method = registers.m_pMethod;
		ptrdiff_t ipIndex = ip - ObjectMemory::ByteAddressOfObjectContents( method->m_byteCodes );
		assert( ipIndex >= 0 && ipIndex < 1024 );
		Trace() << L"{" << method << L"} ";
		Diagnostics::DecodeMethodAt( method, ipIndex, Trace() );
		Trace().flush();
	}

	assert( !registers.m_pActiveProcess->IsWaiting() );
	assert( registers.m_pActiveProcess->Next()->IsNil() );

	registers.m_instructionPointer = oldIp;
	registers.m_stackPointer = oldSp;
}

void ExecutionTrace::CountBytecode( unsigned opcode )
{
	m_bytecodeCounts[ opcode ]++;
	m_bytecodePairCounts[ m_lastBytecode * 256 + opcode ]++;
	m_lastBytecode = opcode;
}

void ExecutionTrace::CountPrimitive( size_t index )
{
	m_primitiveCounts[ index ]++;
}

void ExecutionTrace::DumpBytecodeCounts( bool clear )
{
	Trace()
		<< std::endl
		<< L"Bytecode invocation counts" << std::endl
		<< L"-----------------------------" << std::endl;
	for( auto i = 0; i < 256; i++ ) {
		Trace() << std::dec << i << L": " << m_bytecodeCounts[ i ] << std::endl;
		if( clear )
			m_bytecodeCounts[ i ] = 0;
	}
	Trace()
		<< L"-----------------------------" << std::endl
		<< std::endl;

	Trace()
		<< std::endl
		<< L"Bytecode pair counts" << std::endl
		<< L"-----------------------------" << std::endl;
	for( auto i = 0; i < 256; i++ ) {
		for( auto j = 0; j < 256; j++ ) {
			Trace() << m_bytecodePairCounts[ i * 256 + j ] << L' ';
			if( clear )
				m_bytecodePairCounts[ i * 256 + j ] = 0;
		}
		Trace() << std::endl;
	}
	Trace()
		<< L"-----------------------------" << std::endl
		<< std::endl;
}

void ExecutionTrace::DumpPrimitiveCounts( bool clear )
{
	Trace()
		<< std::endl
		<< L"Primitive invocation counts" << std::endl
		<< L"-----------------------------" << std::endl;
	for( auto i = 0; i <= PRIMITIVE_MAX; i++ ) {
		Trace() << std::dec << i << L": " << m_primitiveCounts[ i ] << std::endl;
		if( clear )
			m_primitiveCounts[ i ] = 0;
	}

	Trace()
		<< L"-----------------------------" << std::endl
		<< std::endl;
}

// The export: set the level, answering the previous one. The function has its
// own name, so as not to clash with the class; the export keeps the name it
// has always had.
#pragma comment( linker, "/EXPORT:_ExecutionTrace@4=SetExecutionTraceLevel" )
extern "C" int SetExecutionTraceLevel( int level )
{
	return ExecutionTrace::SetLevel( level );
}

#endif
