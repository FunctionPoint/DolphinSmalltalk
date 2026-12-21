// ObjectPrinter.cpp: the debug printers for Smalltalk objects (ObjectPrinter.h)

#include "pch.h"
#include "Ist.h"

#include "Interpreter.h"
#include "VirtualMachine.h"
#include "StObject.h"
#include "StMethod.h"
#include "StArray.h"
#include "StString.h"
#include "StAssociation.h"
#include "StBehavior.h"
#include "StLargeInteger.h"
#include "StCharacter.h"
#include "StProcess.h"
#include "StClassDescription.h"
#include "StMessage.h"
#include "StContext.h"
#include "StBlockClosure.h"
#include "StFloat.h"
#include "StExternal.h"
#include "Utf16StringBuffer.h"
#include "ObjectPrinter.h"

using namespace St;

namespace {
	// An object of a class that has no printer of its own
	class UnknownOte : public Ote
	{
	};
}

static void PrintChars( std::wostream& stream, const char16_t* pwsz, size_t len )
{
	size_t end = min( len, 80 );
	for( size_t i = 0; i < end; i++ ) {
		wchar_t ch = pwsz[ i ];
		if( !iswprint( ch ) )
			stream << L"\\x" << std::hex << (unsigned) ch;
		else
			stream << ch;
	}

	if( len > end )
		stream << L"...";

	//	stream.unlock();
}

std::wostream& operator<<( std::wostream& stream, const std::string& str )
{
	Utf16StringBuffer buf( CP_UTF8, str.c_str(), str.size() );
	PrintChars( stream, buf, buf.Count() );
	return stream;
}

// Helper to dump characters to the tracestream
// Unprintable characters are printed in hex
std::wostream& operator<<( std::wostream& stream, const StringOte* oteChars )
{
	//    stream.lock();

	if( oteChars->IsNil() )
		return stream << L"nil";
	if( !oteChars->IsNullTerminated() ) {
		stream << L"**Non-string object: " << (Ote*) oteChars << L"**";
	} else {
		StringEncoding encoding = oteChars->m_oteClass->m_location->m_instanceSpec.encoding;
		switch( encoding ) {
		case StringEncoding::Ansi: {
			Utf16StringBuffer buf( VirtualMachine::Current().Characters().AnsiCodePage(), reinterpret_cast<const AnsiStringOte*>( oteChars )->m_location->m_characters, oteChars->BytesSize() );
			PrintChars( stream, buf, buf.Count() );
			break;
		}
		case StringEncoding::Utf8: {
			Utf16StringBuffer buf( CP_UTF8, ( LPCCH ) reinterpret_cast<const Utf8StringOte*>( oteChars )->m_location->m_characters, oteChars->BytesSize() );
			PrintChars( stream, buf, buf.Count() );
			break;
		}
		case StringEncoding::Utf16:
			PrintChars( stream, reinterpret_cast<const Utf16StringOte*>( oteChars )->m_location->m_characters, oteChars->BytesSize() / sizeof( Utf16String::CodeUnit ) );
			break;
		default:
		case StringEncoding::Utf32:
			stream << L"String with encoding " << (int) encoding;
			break;
		}
	}

	return stream;
}

std::wostream& operator<<( std::wostream& st, const CompiledMethod& method )
{
	return st << method.m_methodClass << L">>" << method.m_selector;
}

std::wostream& operator<<( std::wostream& st, const MethodOte* ote )
{
	if( ote->IsNil() )
		return st << L"nil";
	BehaviorOte* oteClass = ote->m_oteClass;
	if( oteClass == Pointers.ClassCompiledExpression )
		st << L"a CompiledExpression";
	else if( oteClass == Pointers.ClassCompiledMethod || oteClass == Pointers.ClassExternalMethod )
		st << *ote->m_location;
	else
		st << L"**Non-method: " << reinterpret_cast<const Ote*>( ote ) << L"**";
	return st;
}

std::wostream& operator<<( std::wostream& st, const AnsiStringOte* ote )
{
	if( ote->IsNil() )
		return st << L"nil";
	if( !ObjectMemory::IsKindOf( ToOop( ote ), Pointers.ClassAnsiString ) ) {
		// Expected a String Oop, but got something else
		st << L"**Non-ByteString: " << reinterpret_cast<const Ote*>( ote ) << L"**";
	} else {
		st << L"'";
		Utf16StringBuffer buf( VirtualMachine::Current().Characters().AnsiCodePage(), ote->m_location->m_characters, ote->BytesSize() );
		PrintChars( st, buf, buf.Count() );
		st << L"'";
	}
	return st;
}

std::wostream& operator<<( std::wostream& st, const Utf8StringOte* ote )
{
	if( ote->IsNil() )
		return st << L"nil";
	if( !ObjectMemory::IsKindOf( ToOop( ote ), Pointers.ClassUtf8String ) ) {
		// Expected a String Oop, but got something else
		st << L"**Non-Utf8String: " << reinterpret_cast<const Ote*>( ote ) << L"**";
	} else {
		st << L"8'";
		Utf16StringBuffer buf( CP_UTF8, (LPCCH) ote->m_location->m_characters, ote->BytesSize() );
		PrintChars( st, buf, buf.Count() );
		st << L"'";
	}
	return st;
}

std::wostream& operator<<( std::wostream& st, const Utf16StringOte* ote )
{
	if( ote->IsNil() )
		return st << L"nil";
	if( !ObjectMemory::IsKindOf( ToOop( ote ), Pointers.ClassUtf16String ) ) {
		// Expected a String Oop, but got something else
		st << L"**Non-Utf16String: " << reinterpret_cast<const Ote*>( ote ) << L"**";
	} else {
		st << L"L'";
		PrintChars( st, ote->m_location->m_characters, ote->BytesSize() / sizeof( Utf16String::CodeUnit ) );
		st << L"'";
	}
	return st;
}

std::wostream& operator<<( std::wostream& stream, const Class& cl )
{
	return stream << (StringOte*) cl.m_name;
}

std::wostream& operator<<( std::wostream& stream, const ClassOte* ote )
{
	if( ote->IsNil() )
		return stream << L"nil";

	if( !ote->m_oteClass->IsMetaclass() )
		// Expected a Class Oop, but got something else
		return stream << L"**Non-class: " << reinterpret_cast<const Ote*>( ote ) << L"**";
	else
		return stream << *ote->m_location;
}

std::wostream& operator<<( std::wostream& stream, const MetaClass& meta )
{
	return stream << meta.m_instanceClass << L" class";
}

std::wostream& operator<<( std::wostream& stream, const SymbolOte* ote )
{
	if( ote->IsNil() )
		return stream << L"nil";

	if( !ObjectMemory::IsKindOf( ToOop( ote ), Pointers.ClassSymbol ) )
		// Expected a Symbol Oop, but got something else
		return stream << L"**Non-symbol: " << reinterpret_cast<const Ote*>( ote ) << L"**";
	else
		// Dump without a # prefix
		return stream << reinterpret_cast<const StringOte*>( ote );
}

std::wostream& operator<<( std::wostream& stream, const BehaviorOte* ote )
{
	if( ote->IsNil() )
		return stream << L"nil";

	if( !ObjectMemory::IsBehavior( ToOop( ote ) ) )
		// Expected a class Oop, but got something else
		return stream << L"**Non-behaviour: " << reinterpret_cast<const Ote*>( ote ) << L"**";
	else
		return ote->IsMetaclass() ? stream << *static_cast<MetaClass*>( ote->m_location ) : stream << *static_cast<Class*>( ote->m_location );
}

std::wostream& operator<<( std::wostream& st, const UnknownOte* ote )
{
	if( ote->IsNil() )
		return st << L"nil";

	return st << L"a " << ote->m_oteClass;
}

std::wostream& operator<<( std::wostream& st, const LargeIntegerOte* ote )
{
	static constexpr int MaxWords = 20;

	if( ote->IsNil() )
		return st << L"nil";

	LargeInteger* li = ote->m_location;
	st << L"a LargeInteger(" << std::hex << std::setfill( L'0' );
	const size_t size = LargeInteger::DigitCount( ote );
	if( size < MaxWords ) {
		for( ptrdiff_t i = size - 1; i >= 0; i-- )
			st << std::setw( 8 ) << li->m_digits[ i ] << L' ';
	} else {
		// Dump only the top and bottom 10 words with middle ellipsis
		for( size_t i = size - 1; i >= size - ( MaxWords / 2 ); i-- )
			st << std::setw( 8 ) << li->m_digits[ i ] << L' ';
		st << L"... ";
		for( ptrdiff_t i = ( MaxWords / 2 ) - 1; i >= 0; i-- )
			st << std::setw( 8 ) << li->m_digits[ i ] << L' ';
	}

	return st << std::setfill( L' ' ) << L')';
}

std::wostream& operator<<( std::wostream& st, const BlockOte* ote )
{
	if( ote->IsNil() )
		return st << L"nil";
	BlockClosure* block = ote->m_location;
	return st << L"[] @ " << std::dec << block->InitialIp() << L" in " << block->m_method;
}

std::wostream& operator<<( std::wostream& st, const ContextOte* ote )
{
	if( ote->IsNil() )
		return st << L"nil";
	Context* ctx = ote->m_location;
	return st << L"a Context for: " << ctx->m_block
			  << L" frame: " << FromOop<const Ote*>( ctx->m_frame );
}

std::wostream& operator<<( std::wostream& st, const VariableBindingOte* ote )
{
	if( ote->IsNil() )
		return st << L"nil";
	VariableBinding* var = ote->m_location;
	return st << var->m_key << L" -> " << FromOop<const Ote*>( var->m_value );
}

std::wostream& operator<<( std::wostream& st, const ProcessOte* ote )
{
	if( ote->IsNil() )
		return st << L"nil";
	Process* proc = ote->m_location;
	st << reinterpret_cast<const UnknownOte*>( ote ) << L"(" << FromOop<const Ote*>( proc->Name() ) << L" base " << proc->Header();
	StackFrame* topFrame;
	Oop* sp = NULL;
	if( proc == Interpreter::ActualActiveProcess() ) {
		st << L"*";
		topFrame = Interpreter::ActiveFrame();
	} else {
		Oop suspFrame = proc->SuspendedFrame();
		if( !IsIntegerObject( suspFrame ) ) {
			st << L" frame=" << FromOop<Ote*>( suspFrame ) << L")";
			return st;
		}

		topFrame = proc->FrameAt( suspFrame );
		sp = proc->SlotAt( topFrame->m_sp );
	}

	return st << L" in " << topFrame->m_method << L" sp=" << sp
			  << L" ip=" << FromOop<Ote*>( topFrame->m_ip )
			  << L" list=" << reinterpret_cast<const Ote*>( proc->SuspendingList() ) << L")";
}

// Whether a code point in the Basic Multilingual Plane has a visible glyph: it
// is a defined character that isn't a control or white space character.
static bool IsGraphic( char32_t codePoint )
{
	if( !U_IS_BMP( codePoint ) )
		return false;
	const wchar_t ch = static_cast<wchar_t>( codePoint );
	WORD type = 0;
	return GetStringTypeW( CT_CTYPE1, &ch, 1, &type )
		   && ( type & C1_DEFINED ) != 0
		   && ( type & ( C1_CNTRL | C1_SPACE | C1_BLANK ) ) == 0;
}

std::wostream& operator<<( std::wostream& st, const CharOte* ote )
{
	if( ote->IsNil() )
		return st << L"nil";
	Character* ch = ote->m_location;
	if( IsBadReadPtr( &ch, sizeof( Character ) ) )
		return st << L"***Bad Character: " << ch;

	st << L'$';
	SmallInteger code = IntegerValueOf( ch->m_code );
	char32_t codePoint = ch->Encoding() == StringEncoding::Ansi ? VirtualMachine::Current().Characters().AnsiToUnicode( code & 0xff ) : code & 0xffffff;
	return IsGraphic( codePoint )
			   ? st << static_cast<wchar_t>( codePoint )
			   : st << L"\\x" << std::hex << static_cast<uint32_t>( codePoint );
}

std::wostream& operator<<( std::wostream& st, const FloatOte* ote )
{
	if( ote->IsNil() )
		return st << L"nil";
	Float* fp = ote->m_location;
	if( IsBadReadPtr( fp, sizeof( Float ) ) )
		return st << L"***Bad Float: " << &fp;
	else
		return st << fp->m_fValue;
}

std::wostream& operator<<( std::wostream& st, const MessageOte* ote )
{
	if( ote->IsNil() )
		return st << L"nil";
	Message* msg = ote->m_location;
	if( IsBadReadPtr( msg, sizeof( Message ) ) )
		return st << L"***Bad Message: " << msg;
	else
		return st << L"Message selector: " << msg->m_selector << L" arguments: " << msg->m_args;
}

std::wostream& operator<<( std::wostream& st, const HandleOte* ote )
{
	if( ote->IsNil() )
		return st << L"nil";
	ExternalHandle* h = ote->m_location;
	st << reinterpret_cast<const UnknownOte*>( ote ) << L'(';
	if( IsBadReadPtr( h, sizeof( ExternalHandle ) ) )
		st << L"***Bad Handle: " << (void*) h;
	else
		st << std::hex << ExternalHandle::Value( ote );
	return st << L')';
}

std::wostream& operator<<( std::wostream& st, const ArrayOte* ote )
{
	// How deep the arrays being printed on this thread are nested
	static thread_local int nesting = 0;
	constexpr int MaxNesting = 3;

	if( ote->IsNil() )
		return st << L"nil";
	if( nesting >= MaxNesting )
		return st << L"#(...)";
	size_t size = ote->PointersSize();
	st << L"#(";
	if( size > 0 ) {
		Array* array = ote->m_location;
		if( IsBadReadPtr( array, SizeOfPointers( size ) ) )
			return st << L"***Bad Array: " << (void*) array;
		else {
			size_t end = min( 40, size );
			nesting++;
			for( size_t i = 0; i < end; i++ )
				st << FromOop<Ote*>( array->m_elements[ i ] ) << L" ";
			nesting--;
			if( end < size )
				st << L"...";
		}
	}
	return st << L")";
}

std::wostream& operator<<( std::wostream& stream, const Ote* ote )
{
	if( IsIntegerObject( ote ) )
		return stream << std::dec << IntegerValueOf( ToOop( ote ) );

	if( ote == NULL )
		return stream << L"NULL Oop";

	// First try an access into the OTE to check if free. If this fails then
	// the OTE is bad
	__try {
		if( ote->IsFree() )
			return stream << L"***Freed object with Oop: " << PVOID( ote ) << ", class: " << ote->m_oteClass;
	} __except( EXCEPTION_EXECUTE_HANDLER ) {
		return stream << L"***Bad Oop: " << PVOID( ote );
	}

	// Handle specific object types
	if( ote == Pointers.Nil )
		stream << L"nil";
	else if( ote == Pointers.True )
		stream << L"true";
	else if( ote == Pointers.False )
		stream << L"false";
	else {
		// We need to examine the class to see what it is
		__try {
			const BehaviorOte* classPointer = ote->m_oteClass;

			__try {
				if( classPointer->IsFree() )
					return stream << L"***Object (Oop " << PVOID( ote ) << L") of the freed class Oop: " << PVOID( classPointer );
			} __except( EXCEPTION_EXECUTE_HANDLER ) {
				// Class OTE is bad
				return stream << L"***Object (Oop " << PVOID( ote ) << L") with bad class Oop: " << PVOID( classPointer );
			}

			if( ote->IsBehavior() )
				stream << reinterpret_cast<const BehaviorOte*>( ote );
			else if( classPointer == Pointers.ClassSymbol )
				stream << reinterpret_cast<const SymbolOte*>( ote );
			else if( classPointer == Pointers.ClassAnsiString )
				stream << reinterpret_cast<const AnsiStringOte*>( ote );
			else if( classPointer == Pointers.ClassUtf8String )
				stream << reinterpret_cast<const Utf8StringOte*>( ote );
			else if( classPointer == Pointers.ClassUtf16String )
				stream << reinterpret_cast<const Utf16StringOte*>( ote );
			else if( classPointer == Pointers.ClassCharacter )
				stream << reinterpret_cast<const CharOte*>( ote );
			else if( classPointer == Pointers.ClassVariableBinding )
				stream << reinterpret_cast<const VariableBindingOte*>( ote );
			else if( classPointer == Pointers.ClassProcess )
				stream << reinterpret_cast<const ProcessOte*>( ote );
			else if( classPointer == Pointers.ClassLargeInteger )
				stream << reinterpret_cast<const LargeIntegerOte*>( ote );
			else if( ObjectMemory::IsKindOf( ote, Pointers.ClassCompiledMethod ) )
				stream << reinterpret_cast<const MethodOte*>( ote );
			else if( classPointer == Pointers.ClassBlockClosure )
				stream << reinterpret_cast<const BlockOte*>( ote );
			else if( classPointer == Pointers.ClassContext )
				stream << reinterpret_cast<const ContextOte*>( ote );
			else if( classPointer == Pointers.ClassMessage )
				stream << reinterpret_cast<const MessageOte*>( ote );
			else if( classPointer == Pointers.ClassFloat )
				stream << reinterpret_cast<const FloatOte*>( ote );
			else if( classPointer == Pointers.ClassExternalHandle )
				stream << reinterpret_cast<const HandleOte*>( ote );
			else if( classPointer == Pointers.ClassArray )
				stream << reinterpret_cast<const ArrayOte*>( ote );
			else
				stream << reinterpret_cast<const UnknownOte*>( ote );
		} __except( EXCEPTION_EXECUTE_HANDLER ) {
			stream << L"***Bad OTE or Object: " << LPVOID( ote ) << L'(' << ote->m_location << L')';
		}
	}

	return stream;
}

std::wostream& PrintFrame( std::wostream& stream, const Process* process, const StackFrame* pFrame )
{
	if( IsBadReadPtr( pFrame, sizeof( StackFrame ) ) )
		stream << L"***Bad frame pointer: " << LPCVOID( pFrame );
	else {
		const Oop* bp = process->SlotAt( pFrame->m_bp );
		MethodOte* oteMethod = pFrame->m_method;
		CompiledMethod* method = oteMethod->m_location;
		SmallInteger ip = IntegerValueOf( pFrame->m_ip );
		if( ip != 0 )
			ip += IsIntegerObject( method->m_byteCodes ) ? 1 : -( static_cast<int>( ObjectByteSize ) - 1 );

		// The frame and the places it refers to, as stack indexes
		stream << L'{' << std::dec << process->IndexOfSp( reinterpret_cast<const Oop*>( pFrame ) )
			   << L": cf " << IntegerValueOf( pFrame->m_caller )
			   << L", sp " << IntegerValueOf( pFrame->m_sp )
			   << L", bp " << IntegerValueOf( pFrame->m_bp )
			   << L", ip " << ip
			   << L", ";

		ContextOte* oteContext;
		Context* ctx;
		if( pFrame->HasContext() ) {
			oteContext = FromOop<ContextOte*>( pFrame->m_environment );
			ctx = oteContext->m_location;
		} else {
			oteContext = NULL;
			ctx = NULL;
		}

		methodargcount_t argc;
		stacktempcount_t stackTempCount;
		if( ctx != NULL && ctx->IsBlockContext() ) {
			stream << L"[] in ";
			const BlockClosure* block;

			if( oteContext->m_oteClass == Pointers.ClassBlockClosure ) {
				block = reinterpret_cast<const BlockOte*>( oteContext )->m_location;
				ctx = NULL;
			} else
				block = ctx->m_block->m_location;

			argc = block->ArgumentCount();
			stackTempCount = block->StackTempsCount();
		} else {
			argc = method->m_header.argumentCount;
			stackTempCount = method->m_header.stackTempCount;
		}

		Oop receiver = *( bp - 1 );
		if( receiver == Oop( Pointers.Nil ) ) {
			stream << method->m_methodClass;
		} else {
			BehaviorOte* receiverClass = (BehaviorOte*) ObjectMemory::FetchClassOf( receiver );
			// assert(ObjectMemory::IsKindOf(pFrame->m_method, superclassOf(Pointers.ClassCompiledMethod)));
			stream << receiverClass;
			if( method->m_methodClass != receiverClass )
				stream << L'(' << method->m_methodClass << L')';
		}
		stream << L">>" << method->m_selector
			   << '}' << std::endl;

		stream << L"	receiver: " << FromOop<Ote*>( receiver ) << std::endl;
		for( auto i = 0u; i < argc; i++ )
			stream << L"	arg[" << std::dec << i << L"]: " << FromOop<Ote*>( *( bp + i ) ) << std::endl;
		for( auto i = 0u; i < stackTempCount; i++ )
			stream << L"	stack temp[" << std::dec << i << L"]: " << FromOop<Ote*>( *( bp + i + argc ) ) << std::endl;

		if( ctx != NULL ) {
			const auto envTempCount = oteContext->PointersSize() - Context::FixedSize;
			for( auto i = 0u; i < envTempCount; i++ )
				stream << L"	env temp[" << std::dec << i << L"]: " << FromOop<Ote*>( ctx->m_tempFrame[ i ] ) << std::endl;
		}

		stream << std::endl;
	}
	return stream;
}
