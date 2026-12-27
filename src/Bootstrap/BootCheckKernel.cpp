// BootCheckKernel.cpp: the mode -kernelcheck of Dolphin.exe, which makes the
// kernel from the base package in an empty object memory, starts the VM on it,
// and describes it (BootCheck.h)
//
// If there were no errors, the VM then runs the first process. Without an
// image its start-up expression quits with the exit code 0; with one it is
// BootSessionManager class>>bootstrap:, which starts the session.
//
// It reads the objects back, and writes lines of fields separated by tabs, in
// the form of the lines of the same kinds in a fingerprint of an image:
//
// C, a class or metaclass: its name, its superclass, its instance
//   specification, its instance variables, its class variables, its shared
//   pools, - (for the categories, which Smalltalk makes), its GUID, the hash
//   of its comment, and its package
// V, a class constant: its class, its name, const and its value
// M, a method: its class and selector, - (for the categories), its package,
//   the size and hash of its source, its header, its byte codes and its
//   literals, sorted
// D, a method that Smalltalk compiles later: its class and selector, and why
// S, a message of the start that signalled an exception (a class-side
//   initialize, or a start-up message): the message and the exception
// B, an empty block of the registry: its name, its initial IP and info, and
//   its method's header, byte codes (as numbers) and source descriptor
// G, a global that isn't a class: its name and the class of its value
// K, a constant of a pool: the pool, the key and the value
// X, a constant whose value is made later: its class or pool, its name and
//   its source
//
// The names in the lists are sorted by their bytes. Each error follows on a
// line that starts with E; among them are the names that the hashed lookups of
// Smalltalk and of the Symbol table wouldn't find, and objects whose
// reference counts are wrong.

#include "pch.h"
#include "Ist.h"
#include "BootCheck.h"
#include "Bootstrap.h"
#include "BytePrimitives.h"
#include "KernelBuilder.h"
#include "ObjectMemory.h"
#include "ProductReader.h"
#include "StArray.h"
#include "StBlockClosure.h"
#include "StAssociation.h"
#include "StClassDescription.h"
#include "StCharacter.h"
#include "StFloat.h"
#include "StHashedCollection.h"
#include "StLargeInteger.h"
#include "StMethod.h"
#include "StString.h"
#include "VirtualMachine.h"

#include <charconv>

using namespace St;

namespace {
constexpr const char* QuitExpression = "BootSessionManager basicNew primQuit: 0";
}

int BootCheck::RunKernel( const std::vector<std::wstring>& arguments, size_t first )
{
	bool isBoot;
	const std::filesystem::path image = Bootstrap::Image( arguments, first, isBoot );
	const ProductSources sources = Bootstrap::Sources( arguments, isBoot ? first + 1 : first );
	const std::string startupExpression = isBoot ? Bootstrap::StartupExpression( image, sources ) : QuitExpression;
	ReadErrors errors;
	ProductDescription product;
	ProductReader reader( Bootstrap::InstallationFolder(), sources, errors );
	reader.Read( product );
	if( product.packages.empty() || product.packages.front().name != "Dolphin" ) {
		Bootstrap::Write( "E\tthe product doesn't start with the base package\r\n" );
		return static_cast<int>( errors.Count() ) + 1;
	}

	VirtualMachine vm( arguments );
	if( !vm.StartEmpty( isBoot ? image.wstring() : std::wstring() ) ) {
		Bootstrap::Write( "E\tthe VM couldn't start with an empty object memory\r\n" );
		return static_cast<int>( errors.Count() ) + 1;
	}
	KernelBuilder builder( product.packages.front(), errors, startupExpression );
	std::ostringstream out;
	if( builder.Build() ) {
		const size_t compiledBeforeStart = builder.CompiledMethodCount();
		builder.Start();
		for( const auto& each : builder.Classes() ) {
			WriteClass( out, reinterpret_cast<PointersOte*>( each.classOte ), false );
			WriteClass( out, reinterpret_cast<PointersOte*>( each.metaclassOte ), true );
			WriteMethods( out, reinterpret_cast<PointersOte*>( each.classOte ), each.definition->name );
			WriteMethods( out, reinterpret_cast<PointersOte*>( each.metaclassOte ), each.definition->name + " class" );
		}
		WriteEmptyBlock( out, "EmptyBlock", Pointers.EmptyBlock );
		WriteEmptyBlock( out, "EmptyDebugBlock", Pointers.EmptyDebugBlock );
		for( const auto& each : builder.DeferredMethods() )
			out << "D\t" << each.method->className << ( each.method->isMeta ? " class>>" : ">>" ) << each.method->selector << '\t' << each.reason << "\r\n";
		for( const auto& each : builder.FailedSteps() )
			out << "S\t" << each.message << '\t' << each.reason << "\r\n";
		WriteGlobals( out, builder );
		for( const auto& each : builder.PendingConstants() )
			out << "X\t" << each.owner << '\t' << each.name << '\t' << each.value << "\r\n";
		CheckLookups( builder, errors );
		size_t unreferenced;
		const size_t wrongCounts = KernelBuilder::CheckReferenceCounts( unreferenced );
		if( wrongCounts > 0 )
			errors.Add( "References", 0, std::to_string( wrongCounts ) + " objects have wrong reference counts" );
		out
			<< builder.Classes().size() << " classes, " << builder.SymbolCount() << " symbols, " << builder.PendingConstants().size()
			<< " constants made later\r\n";
		out
			<< builder.CompiledMethodCount() << " methods compiled, " << builder.CompiledMethodCount() - compiledBeforeStart
			<< " of them after the start, " << builder.DeferredMethods().size() << " left for Smalltalk, " << unreferenced
			<< " objects unreferenced\r\n";
		if( errors.Count() == 0 )
			out << "running the first process: " << startupExpression << "\r\n";
	}
	for( const auto& message : errors.Messages() )
		out << "E\t" << message << "\r\n";
	out << errors.Count() << " errors\r\n";
	Bootstrap::Write( out.str() );
	if( errors.Count() == 0 )
		return vm.RunKernel();
	if( builder.IsStarted() )
		vm.ShutDown();
	return static_cast<int>( std::min<size_t>( errors.Count(), INT_MAX ) );
}

void BootCheck::WriteClass( std::ostringstream& out, PointersOte* behavior, bool isMeta )
{
	const Oop* fields = behavior->m_location->m_fields;
	PointersOte* instanceClass = isMeta ? FromOop<PointersOte*>( fields[ MetaClass::InstanceClassIndex ] ) : behavior;
	const Oop* classFields = instanceClass->m_location->m_fields;
	const std::string name( Text( classFields[ Class::NameIndex ] ) );
	out << "C\t" << name << ( isMeta ? " class" : "" ) << '\t';

	const Oop superclass = fields[ Behavior::SuperclassIndex ];
	if( superclass == ToOop( Pointers.Nil ) )
		out << "nil";
	else if( isMeta && FromOop<Ote*>( superclass )->m_oteClass == Pointers.ClassMetaclass ) {
		const Oop instanceClass = FromOop<PointersOte*>( superclass )->m_location->m_fields[ MetaClass::InstanceClassIndex ];
		out << Text( FromOop<PointersOte*>( instanceClass )->m_location->m_fields[ Class::NameIndex ] ) << " class";
	} else
		out << Text( FromOop<PointersOte*>( superclass )->m_location->m_fields[ Class::NameIndex ] );
	out << '\t' << ( IntegerValueOf( fields[ Behavior::InstanceSpecificationIndex ] ) ) << '\t';
	out << Names( fields[ ClassDescription::InstanceVariablesIndex ], false ) << '\t';
	if( isMeta )
		out << "\t\t\t\t";
	else
		out
			<< Names( classFields[ Class::ClassPoolIndex ], true ) << '\t' << Names( classFields[ Class::SharedPoolsIndex ], false ) << "\t-\t"
			<< Guid( classFields[ Class::GuidIndex ] ) << '\t';
	const Oop comment = classFields[ Class::CommentIndex ];
	if( comment == ToOop( Pointers.Nil ) )
		out << "nocomment";
	else {
		const std::string text = KernelBuilder::Unquote( Text( comment ) );
		out << BytePrimitives::HashBytes( reinterpret_cast<const uint8_t*>( text.data() ), text.size() );
	}
	out << "\tDolphin\r\n";

	if( isMeta || classFields[ Class::ClassPoolIndex ] == ToOop( Pointers.Nil ) )
		return;
	PointersOte* pool = FromOop<PointersOte*>( classFields[ Class::ClassPoolIndex ] );
	for( size_t i = FixedFieldsOf( pool ); i < pool->PointersSize(); i++ ) {
		const Oop element = pool->m_location->m_fields[ i ];
		if( element == ToOop( Pointers.Nil ) || !FromOop<Ote*>( element )->IsImmutable() )
			continue;
		const Oop* binding = FromOop<PointersOte*>( element )->m_location->m_fields;
		out
			<< "V\t" << name << '\t' << Text( binding[ VariableBinding::KeyIndex ] ) << "\tconst\t" << Literal( binding[ VariableBinding::ValueIndex ] )
			<< "\r\n";
	}
}

void BootCheck::WriteMethods( std::ostringstream& out, PointersOte* behavior, const std::string& name )
{
	const Oop nil = ToOop( Pointers.Nil );
	if( behavior->m_location->m_fields[ Behavior::MethodDictionaryIndex ] == nil )
		return;
	PointersOte* dictionary = FromOop<PointersOte*>( behavior->m_location->m_fields[ Behavior::MethodDictionaryIndex ] );
	PointersOte* methods = FromOop<PointersOte*>( dictionary->m_location->m_fields[ MethodDictionary::MethodArrayIndex ] );
	for( size_t i = MethodDictionary::FixedSize; i < dictionary->PointersSize(); i++ ) {
		const Oop selector = dictionary->m_location->m_fields[ i ];
		if( selector == nil )
			continue;
		PointersOte* method = FromOop<PointersOte*>( methods->m_location->m_fields[ i - MethodDictionary::FixedSize ] );
		const Oop* fields = method->m_location->m_fields;
		out << "M\t" << name << ">>" << Text( selector ) << "\t-\tDolphin\t";
		const Oop source = fields[ CompiledMethod::SourceIndex ];
		if( source == nil || IsIntegerObject( source ) )
			out << "nosource";
		else
			out << FromOop<BytesOte*>( source )->BytesSize() << ':' << KernelBuilder::Hash( source );
		out << '\t' << IntegerValueOf( fields[ CompiledMethod::HeaderIndex ] ) << '\t';

		// Packed byte codes are the bytes of the Oop, as many as up to the last
		// that isn't zero (CompiledCode>>byteCodes)
		const Oop byteCodes = fields[ CompiledMethod::ByteCodesIndex ];
		if( IsIntegerObject( byteCodes ) ) {
			uint8_t bytes[ sizeof( Oop ) ];
			size_t size = 0;
			for( Oop remaining = byteCodes; size == 0 || remaining != 0; remaining >>= 8 )
				bytes[ size++ ] = static_cast<uint8_t>( remaining );
			out << BytesLiteral( bytes, size );
		} else if( byteCodes == nil )
			out << "nobytes";
		else
			out << Literal( byteCodes );

		std::vector<std::string> literals;
		for( size_t j = CompiledMethod::LiteralStart; j < method->PointersSize(); j++ )
			literals.push_back( Literal( fields[ j ] ) );
		std::sort( literals.begin(), literals.end() );
		out << "\t#(";
		for( size_t j = 0; j < literals.size(); j++ )
			out << ( j == 0 ? "" : " " ) << StringPrintString( literals[ j ] );
		out << ")\r\n";
	}
}

void BootCheck::WriteEmptyBlock( std::ostringstream& out, const char* name, const BlockOte* block )
{
	const Oop* fields = reinterpret_cast<const PointersOte*>( block )->m_location->m_fields;
	const PointersOte* method = FromOop<PointersOte*>( fields[ BlockClosure::MethodIndex ] );
	const Oop* methodFields = method->m_location->m_fields;
	out
		<< "B\t" << name << '\t' << IntegerValueOf( fields[ BlockClosure::InitialIpIndex ] ) << '\t' << IntegerValueOf( fields[ BlockClosure::InfoIndex ] )
		<< '\t' << IntegerValueOf( methodFields[ CompiledMethod::HeaderIndex ] ) << "\t#[";
	const Oop byteCodes = methodFields[ CompiledMethod::ByteCodesIndex ];
	std::vector<uint8_t> bytes;
	if( IsIntegerObject( byteCodes ) ) {
		for( Oop remaining = byteCodes; bytes.empty() || remaining != 0; remaining >>= 8 )
			bytes.push_back( static_cast<uint8_t>( remaining ) );
	} else {
		const BytesOte* array = FromOop<BytesOte*>( byteCodes );
		bytes.assign( array->m_location->m_fields, array->m_location->m_fields + array->BytesSize() );
	}
	for( size_t i = 0; i < bytes.size(); i++ )
		out << ( i == 0 ? "" : " " ) << static_cast<int>( bytes[ i ] );
	out
		<< "]\t" << Literal( methodFields[ CompiledMethod::SourceIndex ] ) << '\t'
		<< ( method->m_location->m_fields[ CompiledMethod::LiteralStart ] == ToOop( block ) ? "self" : "other" ) << "\r\n";
}

void BootCheck::WriteGlobals( std::ostringstream& out, const KernelBuilder& builder )
{
	PointersOte* smalltalk = builder.Smalltalk();
	const size_t fixedFields = FixedFieldsOf( smalltalk );
	for( size_t i = fixedFields; i < smalltalk->PointersSize(); i++ ) {
		const Oop element = smalltalk->m_location->m_fields[ i ];
		if( element == ToOop( Pointers.Nil ) )
			continue;
		const Oop* binding = FromOop<PointersOte*>( element )->m_location->m_fields;
		const Oop value = binding[ VariableBinding::ValueIndex ];
		if( !IsIntegerObject( value ) && FromOop<Ote*>( value )->IsBehavior() )
			continue;
		const std::string name( Text( binding[ VariableBinding::KeyIndex ] ) );
		out << "G\t" << name << '\t' << ClassNameOf( value ) << "\r\n";
		if( ClassNameOf( value ) != "PoolConstantsDictionary" )
			continue;
		PointersOte* pool = FromOop<PointersOte*>( value );
		const size_t poolFixedFields = FixedFieldsOf( pool );
		for( size_t j = poolFixedFields; j < pool->PointersSize(); j++ ) {
			const Oop constant = pool->m_location->m_fields[ j ];
			if( constant == ToOop( Pointers.Nil ) )
				continue;
			const Oop* constantFields = FromOop<PointersOte*>( constant )->m_location->m_fields;
			out
				<< "K\t" << name << '\t' << Text( constantFields[ VariableBinding::KeyIndex ] ) << '\t'
				<< Literal( constantFields[ VariableBinding::ValueIndex ] ) << "\r\n";
		}
	}
}

void BootCheck::CheckLookups( const KernelBuilder& builder, ReadErrors& errors )
{
	// Look each class up as Dictionary>>findKeyOrNil: and Symbol class>>
	// findInterned: would
	PointersOte* smalltalk = builder.Smalltalk();
	const size_t fixedFields = FixedFieldsOf( smalltalk );
	const size_t capacity = smalltalk->PointersSize() - fixedFields;
	ArrayOte* table = builder.SymbolTable();
	for( const auto& each : builder.Classes() ) {
		const std::string& name = each.definition->name;
		const uint32_t hash = BytePrimitives::HashBytes( reinterpret_cast<const uint8_t*>( name.data() ), name.size() );
		size_t index = hash % capacity;
		bool found = false;
		for( ;; ) {
			const Oop element = smalltalk->m_location->m_fields[ fixedFields + index ];
			if( element == ToOop( Pointers.Nil ) )
				break;
			const Oop* binding = FromOop<PointersOte*>( element )->m_location->m_fields;
			if( Text( binding[ VariableBinding::KeyIndex ] ) == name ) {
				found = binding[ VariableBinding::ValueIndex ] == ToOop( each.classOte );
				break;
			}
			index = ( index + 1 ) % capacity;
		}
		if( !found )
			errors.Add( "Smalltalk", 0, "doesn't find " + name );

		const Oop bucket = table->m_location->m_elements[ hash % table->PointersSize() ];
		found = false;
		if( bucket != ToOop( Pointers.Nil ) ) {
			PointersOte* weakArray = FromOop<PointersOte*>( bucket );
			for( size_t i = 0; i < weakArray->PointersSize(); i++ )
				found = found || Text( weakArray->m_location->m_fields[ i ] ) == name;
		}
		if( !found )
			errors.Add( "Symbol table", 0, "doesn't find " + name );
	}
}

std::string_view BootCheck::Text( Oop string )
{
	const BytesOte* ote = FromOop<BytesOte*>( string );
	return std::string_view( reinterpret_cast<const char*>( ote->m_location->m_fields ), ote->BytesSize() );
}

std::string BootCheck::Names( Oop collection, bool isPool )
{
	// The names in an Array of Strings or Symbols, or the keys of a pool, as
	// the printString of an Array of Strings
	std::vector<std::string> names;
	if( collection != ToOop( Pointers.Nil ) ) {
		PointersOte* ote = FromOop<PointersOte*>( collection );
		for( size_t i = isPool ? FixedFieldsOf( ote ) : 0; i < ote->PointersSize(); i++ ) {
			const Oop element = ote->m_location->m_fields[ i ];
			if( element == ToOop( Pointers.Nil ) )
				continue;
			names.emplace_back( Text( isPool ? FromOop<PointersOte*>( element )->m_location->m_fields[ VariableBinding::KeyIndex ] : element ) );
		}
	}
	std::sort( names.begin(), names.end() );
	std::string answer = "#(";
	for( size_t i = 0; i < names.size(); i++ )
		answer += ( i == 0 ? "'" : " '" ) + names[ i ] + "'";
	return answer + ")";
}

std::string BootCheck::Guid( Oop guid )
{
	if( guid == ToOop( Pointers.Nil ) )
		return "nil";
	const BytesOte* ote = FromOop<BytesOte*>( guid );
	wchar_t text[ 40 ];
	::StringFromGUID2( *reinterpret_cast<const GUID*>( ote->m_location->m_fields ), text, 40 );
	std::string answer = "a GUID(";
	for( const wchar_t* ch = text; *ch != 0; ch++ )
		answer += static_cast<char>( ::towlower( *ch ) );
	return answer + ")";
}

std::string BootCheck::Literal( Oop value )
{
	// As the fingerprint describes a literal
	if( IsIntegerObject( value ) )
		return "SmallInteger:" + std::to_string( IntegerValueOf( value ) );
	if( value == ToOop( Pointers.Nil ) )
		return "nil";
	if( value == ToOop( Pointers.True ) )
		return "true";
	if( value == ToOop( Pointers.False ) )
		return "false";
	const Ote* ote = FromOop<Ote*>( value );
	const BehaviorOte* behavior = ote->m_oteClass;
	if( behavior == Pointers.ClassSymbol )
		return "Symbol:" + SymbolPrintString( Text( value ) );
	if( behavior == Pointers.ClassCharacter ) {
		// By its code point, as U+ and hexadecimal: an ANSI character's code is
		// in the ANSI code page
		const uint32_t code = static_cast<uint32_t>( IntegerValueOf( reinterpret_cast<const CharOte*>( ote )->m_location->m_code ) );
		uint32_t codePoint = code & 0xFFFFFF;
		if( static_cast<StringEncoding>( code >> 24 ) == StringEncoding::Ansi && codePoint >= 0x80 ) {
			const char ansi = static_cast<char>( codePoint );
			wchar_t wide = 0;
			::MultiByteToWideChar( CP_ACP, 0, &ansi, 1, &wide, 1 );
			codePoint = wide;
		}
		char hex[ 16 ];
		auto end = std::to_chars( hex, hex + sizeof( hex ), codePoint, 16 ).ptr;
		std::string digits( hex, end );
		std::transform( digits.begin(), digits.end(), digits.begin(), []( char ch ) { return static_cast<char>( ::toupper( ch ) ); } );
		return "Character:U+" + digits;
	}
	if( behavior == Pointers.ClassFloat )
		return "Float:" + FloatPrintString( reinterpret_cast<const FloatOte*>( ote )->m_location->m_fValue );
	if( behavior == Pointers.ClassLargeInteger )
		return "LargeInteger:" + LargeIntegerPrintString( reinterpret_cast<const LargeIntegerOte*>( ote ) );
	if( behavior == Pointers.ClassVariableBinding ) {
		const Oop key = FromOop<PointersOte*>( value )->m_location->m_fields[ VariableBinding::KeyIndex ];
		const bool isSymbol = FromOop<Ote*>( key )->m_oteClass == Pointers.ClassSymbol;
		return "Binding:" + ( isSymbol ? SymbolPrintString( Text( key ) ) : StringPrintString( Text( key ) ) ) +
			( ote->IsImmutable() ? ":const" : "" );
	}
	if( behavior == Pointers.ClassArray ) {
		std::string answer = "Array(";
		const PointersOte* array = FromOop<PointersOte*>( value );
		for( size_t i = 0; i < array->PointersSize(); i++ )
			answer += " " + Literal( array->m_location->m_fields[ i ] );
		return answer + ")";
	}
	if( ote->IsBytes() ) {
		const BytesOte* bytes = FromOop<BytesOte*>( value );
		if( behavior == Pointers.ClassUtf16String ) {
			// Its size in characters, and the hash of its UTF-8 encoding
			const wchar_t* text = reinterpret_cast<const wchar_t*>( bytes->m_location->m_fields );
			const int length = static_cast<int>( bytes->BytesSize() / sizeof( wchar_t ) );
			std::string utf8( static_cast<size_t>( ::WideCharToMultiByte( CP_UTF8, 0, text, length, nullptr, 0, nullptr, nullptr ) ), '\0' );
			::WideCharToMultiByte( CP_UTF8, 0, text, length, utf8.data(), static_cast<int>( utf8.size() ), nullptr, nullptr );
			return "String:" + std::to_string( length ) + ":" +
				std::to_string( BytePrimitives::HashBytes( reinterpret_cast<const uint8_t*>( utf8.data() ), utf8.size() ) );
		}
		if( ote->IsNullTerminated() )
			return "String:" + std::to_string( bytes->BytesSize() ) + ":" +
				std::to_string( BytePrimitives::HashBytes( bytes->m_location->m_fields, bytes->BytesSize() ) );
		return BytesLiteral( bytes->m_location->m_fields, bytes->BytesSize() );
	}
	const std::string className = ClassNameOf( value );
	if( className == "Fraction" ) {
		// Its numerator and denominator
		const Oop* fields = FromOop<PointersOte*>( value )->m_location->m_fields;
		auto part = [ & ]( Oop number ) { return IsIntegerObject( number ) ? std::to_string( IntegerValueOf( number ) ) : Literal( number ); };
		return "Fraction:(" + part( fields[ 0 ] ) + "/" + part( fields[ 1 ] ) + ")";
	}
	return "Object:" + className;
}

std::string BootCheck::BytesLiteral( const uint8_t* bytes, size_t size )
{
	return "Bytes:" + std::to_string( size ) + ":" + std::to_string( BytePrimitives::HashBytes( bytes, size ) );
}

std::string BootCheck::SymbolPrintString( std::string_view name )
{
	// #name if it reads as a literal Symbol without quotes: an identifier, a
	// keyword selector or a binary selector
	auto isLetter = []( char ch ) { return ( ch >= 'A' && ch <= 'Z' ) || ( ch >= 'a' && ch <= 'z' ) || ch == '_'; };
	auto isDigit = []( char ch ) { return ch >= '0' && ch <= '9'; };
	bool isPlain = !name.empty();
	if( isPlain && isLetter( name.front() ) ) {
		bool atStart = true;
		for( size_t i = 0; i < name.size() && isPlain; i++ ) {
			const char ch = name[ i ];
			if( ch == ':' ) {
				isPlain = !atStart;
				atStart = true;
			} else if( atStart ) {
				isPlain = isLetter( ch );
				atStart = false;
			} else
				isPlain = isLetter( ch ) || isDigit( ch );
		}
		isPlain = isPlain && ( name.back() == ':' || name.find( ':' ) == std::string_view::npos );
	} else if( isPlain ) {
		isPlain = name.find_first_not_of( "!%&*+,-/<=>?@\\~|" ) == std::string_view::npos;
	}
	return isPlain ? "#" + std::string( name ) : "#" + StringPrintString( name );
}

std::string BootCheck::StringPrintString( std::string_view text )
{
	return KernelBuilder::Quote( text );
}

std::string BootCheck::FloatPrintString( double value )
{
	// The shortest digits that read back, with a fraction or an exponent as
	// Float>>printOn: writes them
	char text[ 64 ];
	std::string answer( text, std::to_chars( text, text + sizeof( text ), value ).ptr );
	const size_t exponent = answer.find( 'e' );
	std::string mantissa = answer.substr( 0, exponent );
	if( mantissa.find( '.' ) == std::string::npos && mantissa.find_first_of( "0123456789" ) != std::string::npos )
		mantissa += ".0";
	if( exponent == std::string::npos )
		return mantissa;
	std::string power = answer.substr( exponent + 1 );
	if( !power.empty() && power.front() == '+' )
		power.erase( 0, 1 );
	return mantissa + "e" + power;
}

std::string BootCheck::LargeIntegerPrintString( const LargeIntegerOte* integer )
{
	// In decimal, from the magnitude of the two's complement limbs
	std::vector<uint32_t> limbs( integer->m_location->m_digits, integer->m_location->m_digits + LargeInteger::DigitCount( integer ) );
	const bool negative = !limbs.empty() && static_cast<int32_t>( limbs.back() ) < 0;
	if( negative ) {
		uint64_t carry = 1;
		for( auto& limb : limbs ) {
			const uint64_t sum = static_cast<uint64_t>( static_cast<uint32_t>( ~limb ) ) + carry;
			limb = static_cast<uint32_t>( sum );
			carry = sum >> 32;
		}
	}
	std::string digits;
	while( std::any_of( limbs.begin(), limbs.end(), []( uint32_t limb ) { return limb != 0; } ) ) {
		uint64_t remainder = 0;
		for( auto limb = limbs.rbegin(); limb != limbs.rend(); limb++ ) {
			const uint64_t dividend = ( remainder << 32 ) | *limb;
			*limb = static_cast<uint32_t>( dividend / 10 );
			remainder = dividend % 10;
		}
		digits.insert( digits.begin(), static_cast<char>( '0' + remainder ) );
	}
	if( digits.empty() )
		digits = "0";
	return negative ? "-" + digits : digits;
}

std::string BootCheck::ClassNameOf( Oop object )
{
	// A metaclass is named after its class
	const BehaviorOte* behavior = IsIntegerObject( object ) ? Pointers.ClassSmallInteger : FromOop<Ote*>( object )->m_oteClass;
	const PointersOte* behaviorObject = reinterpret_cast<const PointersOte*>( behavior );
	if( behavior->m_oteClass == Pointers.ClassMetaclass ) {
		const PointersOte* instanceClass = FromOop<PointersOte*>( behaviorObject->m_location->m_fields[ MetaClass::InstanceClassIndex ] );
		return std::string( Text( instanceClass->m_location->m_fields[ Class::NameIndex ] ) ) + " class";
	}
	return std::string( Text( behaviorObject->m_location->m_fields[ Class::NameIndex ] ) );
}

size_t BootCheck::FixedFieldsOf( PointersOte* object )
{
	return object->m_oteClass->m_location->FixedFields();
}
