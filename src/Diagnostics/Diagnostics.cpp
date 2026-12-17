// Diagnostics.cpp: reports on the interpreter's state (Diagnostics.h): the
// active context, the stack, stack traces and the printString of an object,
// for crash dumps and the trace stream; and, in the Debug VM, method
// disassembly and functions to call from the debugger (DumpObject,
// DumpMethod, Diagnostics::ActiveMethod).

#include "pch.h"
#include "Ist.h"

#include "Interpreter.h"
#include "VirtualMachine.h"
#include "Diagnostics.h"
#include "Bytecodes.h"

#include "StObject.h"
#include "StMethod.h" // For CompiledMethod
#include "StArray.h"
#include "StByteArray.h"
#include "StString.h"
#include "StAssociation.h"
#include "StBehavior.h"
#include "StCharacter.h"
#include "StProcess.h"
#include "StClassDescription.h"
#include "StMessage.h"
#include "StContext.h"
#include "StBlockClosure.h"
#include "BytecodeDisassembler.h"
#include "ObjectPrinter.h"

using namespace St;

void Diagnostics::DumpStackEntry( Oop* sp, Process* pProc, std::wostream& stream )
{
	__try {
		stream << L"[" << sp << L": " << std::dec << pProc->IndexOfSp( sp ) << L"]-->";
		Oop objectPointer = *sp;
		Ote* ote = FromOop<Ote*>( objectPointer );
		stream << ote;
#ifdef _DEBUG
		if( !IsIntegerObject( objectPointer ) )
			stream << L", refs " << std::dec << int( ote->m_count );
#endif
		stream << std::endl;
	} __except( EXCEPTION_EXECUTE_HANDLER ) {
		stream << std::endl
			   << L'\t' << L"***CORRUPT STACK ENTRY" << std::endl;
	}
}

/////////////////////////////////////////////////////////////////////////////
// Diagnostic Stream output

//////////////////////////////////////////////////////////
// Dump Active Process info.
static void DumpProcess( ProcessOte* oteProc, std::wostream& logStream )
{
	Process* pProc = oteProc->m_location;
	if( IsBadReadPtr( pProc, sizeof( Process ) ) )
		logStream << L"(***Bad pointer: " << PVOID( pProc ) << L")";
	else
		logStream << L'{' << pProc << L':'
				  << L"size " << std::dec << oteProc->WordSize()
				  << L" words, suspended frame " << FromOop<const Ote*>( pProc->SuspendedFrame() )
				  << std::dec << L", priority " << pProc->Priority()
				  << L", callbacks " << pProc->CallbackDepth()
				  << L", FP control " << std::hex << pProc->FpControl()
				  << L", thread " << pProc->GetOverlappedCall();
	logStream << L'}' << std::endl;
}

//////////////////////////////////////////////////////////
// Current Method info.

static void DumpIp( uint8_t* ip, CompiledMethod* pMethod, std::wostream& logStream )
{
	if( IsBadReadPtr( ip, 1 ) )
		logStream << L"(Bad pointer: " << PVOID( ip ) << L")";
	else {
		// Show the IP index
		if( IsBadReadPtr( pMethod, sizeof( CompiledMethod ) ) ) {
			logStream << L"(Unable to calculate IP index from " << PVOID( ip ) << L")";
		} else {
			ptrdiff_t offsetFromBeginningOfByteCodesObject = ip - ObjectMemory::ByteAddressOfObject( pMethod->m_byteCodes );
			logStream << LPVOID( ip ) << L" (" << std::dec << offsetFromBeginningOfByteCodesObject << L')';
		}
	}
	logStream << std::endl;
}

static void DumpStack( Oop* sp, Process* pProcess, std::wostream& logStream, size_t nDepth )
{
	if( IsBadReadPtr( sp, sizeof( Oop ) ) )
		logStream << L"***Bad stack pointer: " << PVOID( sp ) << std::endl;
	else {
		// Show the SP index
		if( IsBadReadPtr( pProcess, sizeof( Process ) ) ) {
			logStream << L"***Invalid process pointer: " << PVOID( pProcess ) << std::endl;
		} else {
			// A short stack trace
			size_t i = 0;
			ptrdiff_t nSlots = sp - pProcess->m_stack;
			if( static_cast<size_t>( nSlots ) > nDepth ) {
				size_t nHalfDepth = nDepth / 2;
				while( sp >= pProcess->m_stack && i < nHalfDepth ) {
					Diagnostics::DumpStackEntry( sp, pProcess, logStream );
					sp--;
					i++;
				}
				logStream << L"..." << std::endl
						  << L"<" << std::dec << nSlots - nDepth << L" slots omitted>" << std::endl
						  << L"..." << std::endl;

				sp = pProcess->m_stack + nHalfDepth;
				while( sp >= pProcess->m_stack ) {
					Diagnostics::DumpStackEntry( sp, pProcess, logStream );
					sp--;
					i++;
				}
			} else {
				while( sp >= pProcess->m_stack ) {
					Diagnostics::DumpStackEntry( sp, pProcess, logStream );
					sp--;
				}
			}

			logStream << L"<Bottom of stack>" << std::endl;
		}
	}
}

static void DumpBp( Oop* bp, Process* pProcess, std::wostream& logStream )
{
	if( IsBadReadPtr( bp, sizeof( Oop ) ) )
		logStream << L"(Bad pointer: " << PVOID( bp ) << L")";
	else {
		// Show the BP index
		if( IsBadReadPtr( pProcess, sizeof( Process ) ) ) {
			logStream << L"(Unable to calculate SP index from " << PVOID( bp ) << L')';
		} else {
			SmallUinteger index = pProcess->IndexOfSp( bp );
			logStream << bp << L" (" << std::dec << index << L')';
		}
	}
	logStream << std::endl;
}

//////////////////////////////////////////////////////////
// Dump the interpreter context
void Diagnostics::DumpContext( EXCEPTION_POINTERS* pExceptionInfo, std::wostream& logStream )
{
	Interpreter::SaveContextAfterFault( pExceptionInfo );
	DumpContext( logStream );
}

void Diagnostics::DumpContext( std::wostream& logStream )
{
	logStream << L"*----> VM Context <----*" << std::endl;

	__try {
		logStream << L"Process: ";
		DumpProcess( Interpreter::m_registers.m_oteActiveProcess, logStream );
	} __except( EXCEPTION_EXECUTE_HANDLER ) {
		logStream << std::endl
				  << L'\t' << L"***CORRUPT ACTIVE PROCESS OR CONTEXT";
	}

	__try {
		logStream << L"Active Method: " << *Interpreter::m_registers.m_pMethod;
	} __except( EXCEPTION_EXECUTE_HANDLER ) {
		logStream << std::endl
				  << L'\t' << L"***CORRUPT CURRENT METHOD OR CONTEXT";
	}

	__try {
		logStream << std::endl
				  << L"IP: ";
		DumpIp( Interpreter::m_registers.m_instructionPointer, Interpreter::m_registers.m_pMethod, logStream );
	} __except( EXCEPTION_EXECUTE_HANDLER ) {
		logStream << std::endl
				  << L'\t' << L"***CORRUPT IP, METHOD, OR CONTEXT";
	}

	logStream << L"SP: " << Interpreter::m_registers.m_stackPointer << std::endl;

	__try {
		logStream << L"BP: ";
		DumpBp( Interpreter::m_registers.m_basePointer, Interpreter::ActualActiveProcess(), logStream );
	} __except( EXCEPTION_EXECUTE_HANDLER ) {
		logStream << std::endl
				  << L'\t' << L"***CORRUPT SP, PROCESS, OR CONTEXT" << std::endl;
	}

	__try {
		logStream << L"ActiveFrame: ";
		PrintFrame( logStream, Interpreter::m_registers.m_pActiveProcess, Interpreter::m_registers.m_pActiveFrame );
	} __except( EXCEPTION_EXECUTE_HANDLER ) {
		logStream << std::endl
				  << L'\t' << L"***CORRUPT ACTIVE FRAME OR CONTEXT" << std::endl;
	}

	__try {
		logStream << L"New Method: " << Interpreter::m_registers.m_oopNewMethod << std::endl;
	} __except( EXCEPTION_EXECUTE_HANDLER ) {
		logStream << std::endl
				  << L'\t' << L"***CORRUPT NEW METHOD OR CONTEXT" << std::endl;
	}

	__try {
		logStream << L"Message Selector: " << Interpreter::m_oopMessageSelector << std::endl;
	} __except( EXCEPTION_EXECUTE_HANDLER ) {
		logStream << std::endl
				  << L'\t' << L"***CORRUPT SELECTOR OR CONTEXT" << std::endl;
	}
}

/////////////////////////////////////////////////////////////////////////////

void Diagnostics::DumpStack( std::wostream& logStream, size_t nStackDepth )
{
	if( nStackDepth == 0 )
		return;

	logStream << std::endl
			  << L"*----> Stack <----*" << std::endl;
	__try {
		::DumpStack( Interpreter::m_registers.m_stackPointer, Interpreter::ActualActiveProcess(), logStream, nStackDepth );
	} __except( EXCEPTION_EXECUTE_HANDLER ) {
		logStream << std::endl
				  << L'\t' << L"***CORRUPT STACK" << std::endl;
	}
}

void Diagnostics::StackTraceOn( std::wostream& dc, size_t depth )
{
	const Process* process = Interpreter::m_registers.m_pActiveProcess;
	const StackFrame* pFrame = Interpreter::m_registers.m_pActiveFrame;
	Oop returnFrame;
	do {
		if( ::IsBadReadPtr( pFrame, sizeof( StackFrame ) ) ) {
			dc << L"***Invalid frame pointer: " << LPCVOID( pFrame ) << std::endl;
			// Can't continue
			break;
		}

		PrintFrame( dc, process, pFrame );

		returnFrame = pFrame->m_caller;
		pFrame = process->FrameAt( returnFrame );
		depth--;
	} while( depth > 0 && returnFrame != ZeroPointer );

	dc << ( depth == 0 ? "<...more...>" : "<Bottom of stack>" ) << std::endl;
}

/////////////////////////////////////////////////////////////////////////////

#ifdef _DEBUG

namespace {
// The names of a class's instance variables, its superclasses' first
void AppendAllInstVarNames( ClassDescriptionOte* oteClass, std::vector<std::string>& instVarNames )
{
	if( reinterpret_cast<Ote*>( oteClass ) != Pointers.Nil ) {
		ClassDescription* pClass = oteClass->m_location;
		// Recursively walk up to the top of the inheritance hierarchy (found by reaching nil), then append names at
		// each level on the way back down
		AppendAllInstVarNames( reinterpret_cast<ClassDescriptionOte*>( pClass->m_superclass.get() ), instVarNames );
		if( pClass->m_instanceVariables->m_oteClass == Pointers.ClassAnsiString ) {
			// TODO: Use Utf8String
			AnsiStringOte* oteNamesString = reinterpret_cast<AnsiStringOte*>( pClass->m_instanceVariables.get() );
			std::stringstream words( oteNamesString->m_location->m_characters );
			std::string each;
			while( getline( words, each, ' ' ) )
				if( !each.empty() )
					instVarNames.push_back( each );
		} else if( pClass->m_instanceVariables->m_oteClass == Pointers.ClassArray ) {
			ArrayOte* oteNamesArray = pClass->m_instanceVariables;
			Array* pNames = oteNamesArray->m_location;
			for( size_t i = 0; i < oteNamesArray->PointersSize(); i++ ) {
				// TODO: Use Utf8String
				_ASSERTE( ObjectMemory::IsKindOf( pNames->m_elements[ i ], Pointers.ClassAnsiString ) );
				AnsiStringOte* oteEach = FromOop<AnsiStringOte*>( pNames->m_elements[ i ] );
				instVarNames.push_back( oteEach->m_location->m_characters );
			}
		}
		// else ignore (could be nil legitimately)
	}
}

// A VM method as the disassembler reads it
class DisassemblyContext : public BytecodeSource
{
public:
	DisassemblyContext( CompiledMethod* method )
	{
		m_method = method;
		if( IsIntegerObject( method->m_byteCodes ) ) {
			m_cBytes = sizeof( SmallInteger );
			m_pBytes = reinterpret_cast<uint8_t*>( &( method->m_byteCodes ) );
		} else {
			ByteArrayOte* oteBytes = FromOop<ByteArrayOte*>( method->m_byteCodes );
			m_cBytes = oteBytes->BytesSize();
			m_pBytes = oteBytes->m_location->m_elements;
		}

		m_literalFrame = &( method->m_aLiterals[ 0 ] );
		m_instVarNamesInitialized = false;
	}

	uint8_t GetBytecode( size_t ip ) const override
	{
		_ASSERTE( ip < m_cBytes );
		return m_pBytes[ ip ];
	}

	std::string GetInstVar( size_t index ) override
	{
		if( !m_instVarNamesInitialized ) {
			AppendAllInstVarNames( reinterpret_cast<ClassDescriptionOte*>( m_method->m_methodClass.get() ), m_instVarNames );
			m_instVarNamesInitialized = true;
		}
		return m_instVarNames[ index ];
	}

	std::wstring GetLiteralAsString( size_t index ) override
	{
		return Diagnostics::PrintString( m_literalFrame[ index ] );
	}

	std::string GetSpecialSelector( size_t index ) override
	{
		_ASSERTE( index < NumSpecialSelectors );
		return reinterpret_cast<LPCSTR>( Pointers.specialSelectors[ index ]->m_location->m_characters );
	}

private:
	CompiledMethod* m_method;
	size_t m_cBytes;
	uint8_t* m_pBytes;
	Oop* m_literalFrame;
	std::vector<std::string> m_instVarNames;
	bool m_instVarNamesInitialized;
};
}

void Diagnostics::DecodeMethod( CompiledMethod* method, std::wostream* pstream )
{
	std::wostream& stream = pstream != NULL ? *pstream : (std::wostream&) Trace();

	// Report method header
	StMethodHeader hdr = method->m_header;
	stream << L"Method " << method;
	if( hdr.primitiveIndex > 7 )
		stream << L", primitive=" << std::dec << static_cast<int>( hdr.primitiveIndex );
	if( hdr.argumentCount > 0 )
		stream << L"; args=" << std::dec << static_cast<int>( hdr.argumentCount );
	if( hdr.stackTempCount > 0 )
		stream << L"; stack temps=" << std::dec << static_cast<int>( hdr.stackTempCount );
	int envTemps = hdr.envTempCount;
	if( envTemps > 0 ) {
		if( envTemps > 1 )
			stream << L"; env temps=" << std::dec << envTemps - 1;
		stream << L"; needs context";
	}
	stream << std::endl;

	DisassemblyContext info( method );
	BytecodeDisassembler disassembler( info );

	const size_t size = IsIntegerObject( method->m_byteCodes )
							? sizeof( SmallInteger )
							: FromOop<ByteArrayOte*>( method->m_byteCodes )->BytesSize();

	size_t i = 0;
	while( i < size )
		i += disassembler.DisassembleAt( i, stream );
}

void Diagnostics::DecodeMethodAt( CompiledMethod* method, size_t ip, std::wostream& stream )
{
	DisassemblyContext info( method );
	BytecodeDisassembler disassembler( info );
	disassembler.DisassembleAt( ip, stream );
	stream.flush();
}

#endif

std::wstring Diagnostics::PrintString( Oop oop )
{
	std::wstringstream st;
	st << FromOop<Ote*>( oop );
	return st.str();
}

void DumpObject( Ote* const pote )
{
	Trace() << pote << std::endl;
}

#ifdef _DEBUG

const wchar_t* Diagnostics::ActiveMethod()
{
	static std::wstring lastPrinted;
	std::wstringstream stream;
	stream << *Interpreter::m_registers.m_pMethod;
	lastPrinted = stream.str();
	return lastPrinted.c_str();
}

void DumpMethod( CompiledMethod* method )
{
	Diagnostics::DecodeMethod( method );
}

void DumpMethod( Ote* oteMethod )
{
	DumpMethod( static_cast<CompiledMethod*>( oteMethod->m_location ) );
}

#endif // defined(_DEBUG)
