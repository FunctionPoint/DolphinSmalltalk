// KernelBuilderObjects.cpp: the objects that the kernel builder makes for the
// classes and pools, and the count of references (KernelBuilder.h)

#include "pch.h"
#include "Ist.h"
#include "KernelBuilder.h"
#include "BytePrimitives.h"
#include "Interpreter.h"
#include "ObjectMemory.h"
#include "ObjectTable.h"
#include "StArray.h"
#include "StAssociation.h"
#include "StHashedCollection.h"
#include "StString.h"
#include "ZeroCountTable.h"

#include <charconv>

using namespace St;

///////////////////////////////////////////////////////////////////////////////
// Symbols and strings

SymbolOte* KernelBuilder::Intern( std::string_view name )
{
	auto found = m_symbols.find( name );
	if( found != m_symbols.end() )
		return found->second;

	// A Symbol is an immutable Utf8String of class Symbol, in the bucket of the
	// Symbol table that its hash chooses (Symbol class>>addUnique:)
	Utf8StringOte* string = Utf8String::New( name.data(), name.size() );
	string->m_oteClass = Pointers.ClassSymbol;
	string->BeImmutable();
	SymbolOte* symbol = reinterpret_cast<SymbolOte*>( string );
	m_symbols.emplace( std::string( name ), symbol );

	const size_t index = Hash( ToOop( symbol ) ) % m_symbolTable->PointersSize();
	Oop& bucket = m_symbolTable->m_location->m_elements[ index ];
	if( bucket == ToOop( Pointers.Nil ) ) {
		PointersOte* weakArray = NewInstance( "WeakArray", 1 );
		weakArray->m_flags.weakOrZ = true;
		Store( weakArray, 0, ToOop( symbol ) );
		Store( AsPointers( m_symbolTable ), index, ToOop( weakArray ) );
	} else {
		PointersOte* weakArray = FromOop<PointersOte*>( bucket );
		const size_t size = weakArray->PointersSize();
		ObjectMemory::Resize( weakArray, size + 1, false );
		Store( weakArray, size, ToOop( symbol ) );
	}
	return symbol;
}

Oop KernelBuilder::NewString( std::string_view utf8 )
{
	// Of the class that the compiler gives a string literal
	if( utf8.empty() )
		return ToOop( Pointers.EmptyString );
	if( std::all_of( utf8.begin(), utf8.end(), []( char ch ) { return static_cast<unsigned char>( ch ) < 0x80; } ) )
		return ToOop( AnsiString::New( utf8.data(), utf8.size() ) );
	return ToOop( Utf8String::New( utf8.data(), utf8.size() ) );
}

Oop KernelBuilder::NewStrings( const std::vector<std::string>& names ) const
{
	// An Array of Strings, or nil if there are none
	if( names.empty() )
		return ToOop( Pointers.Nil );
	std::vector<Oop> strings;
	for( const auto& each : names )
		strings.push_back( NewString( each ) );
	return ToOop( NewArray( strings ) );
}

Oop KernelBuilder::NewSymbols( const std::vector<std::string>& names )
{
	// An Array of Symbols, or nil if there are none
	if( names.empty() )
		return ToOop( Pointers.Nil );
	std::vector<Oop> symbols;
	for( const auto& each : names )
		symbols.push_back( ToOop( Intern( each ) ) );
	return ToOop( NewArray( symbols ) );
}

std::string KernelBuilder::Unquote( std::string_view literal )
{
	std::string answer;
	if( literal.size() >= 2 && literal.front() == '\'' && literal.back() == '\'' )
		literal = literal.substr( 1, literal.size() - 2 );
	for( size_t i = 0; i < literal.size(); i++ ) {
		answer += literal[ i ];
		if( literal[ i ] == '\'' && i + 1 < literal.size() && literal[ i + 1 ] == '\'' )
			i++;
	}
	return answer;
}

std::string KernelBuilder::Quote( std::string_view text )
{
	std::string answer = "'";
	for( char ch : text ) {
		answer += ch;
		if( ch == '\'' )
			answer += ch;
	}
	return answer + "'";
}

///////////////////////////////////////////////////////////////////////////////
// Collections

ArrayOte* KernelBuilder::NewArray( const std::vector<Oop>& elements ) const
{
	ArrayOte* array = Array::New( elements.size() );
	for( size_t i = 0; i < elements.size(); i++ )
		Store( AsPointers( array ), i, elements[ i ] );
	return array;
}

VariableBindingOte* KernelBuilder::NewBinding( Oop key, Oop value )
{
	PointersOte* binding = ObjectMemory::NewPointerObject( Pointers.ClassVariableBinding, VariableBinding::FixedSize );
	Put( binding, VariableBinding::KeyIndex, key );
	Put( binding, VariableBinding::ValueIndex, value );
	return reinterpret_cast<VariableBindingOte*>( binding );
}

PointersOte* KernelBuilder::NewDictionary( std::string_view className, const std::vector<VariableBindingOte*>& bindings )
{
	// A Dictionary of the class, which holds its bindings in its indexed
	// variables after its named ones (Dictionary>>findKeyOrNil:)
	auto found = m_classIndex.find( className );
	if( found == m_classIndex.end() ) {
		Error( "the base package must define " + std::string( className ) );
		return nullptr;
	}
	const size_t fixedFields = m_classes[ found->second ].fixedFields;
	const size_t capacity = HashedCapacity( bindings.size() );
	PointersOte* dictionary = NewInstance( className, fixedFields + capacity );
	Put( dictionary, SetBase::TallyIndex, IntegerObjectOf( bindings.size() ) );
	for( VariableBindingOte* binding : bindings ) {
		const Oop key = AsPointers( binding )->m_location->m_fields[ VariableBinding::KeyIndex ];
		size_t index = Hash( key ) % capacity;
		while( dictionary->m_location->m_fields[ fixedFields + index ] != ToOop( Pointers.Nil ) )
			index = ( index + 1 ) % capacity;
		Put( dictionary, fixedFields + index, binding );
	}
	return dictionary;
}

PointersOte* KernelBuilder::NewInstance( std::string_view className, size_t size )
{
	return ObjectMemory::NewPointerObject( ClassNamed( className ), size );
}

MethodDictOte* KernelBuilder::NewMethodDictionary( size_t methodCount )
{
	// Room for the methods without growing: a power of 2, of which at most
	// three quarters are used (MethodDictionary>>privateAt:put:), and the
	// Array of the methods beside the selectors
	size_t capacity = 4;
	while( ( capacity - methodCount ) * 4 < capacity || capacity < methodCount )
		capacity *= 2;
	PointersOte* dictionary = NewInstance( "MethodDictionary", MethodDictionary::FixedSize + capacity );
	Put( dictionary, SetBase::TallyIndex, ZeroPointer );
	Put( dictionary, MethodDictionary::MethodArrayIndex, Array::New( capacity ) );
	return reinterpret_cast<MethodDictOte*>( dictionary );
}

size_t KernelBuilder::HashedCapacity( size_t count )
{
	// As Set class>>sizeFor: chooses it: a prime with room for half as many
	// again, so that the collection doesn't grow when it is full
	if( count < 3 )
		return 3;
	size_t capacity = ( count + ( ( count + 1 ) >> 1 ) ) | 1;
	auto isPrime = []( size_t n ) {
		for( size_t divisor = 3; divisor * divisor <= n; divisor += 2 ) {
			if( n % divisor == 0 )
				return false;
		}
		return true;
	};
	while( !isPrime( capacity ) )
		capacity += 2;
	return capacity;
}

uint32_t KernelBuilder::Hash( const Oop key )
{
	// String>>hash, which is the hash of the UTF-8 encoding. The keys are names,
	// which are ASCII, so an AnsiString's bytes are their own UTF-8.
	const BytesOte* string = FromOop<BytesOte*>( key );
	return BytePrimitives::HashBytes( string->m_location->m_fields, string->BytesSize() );
}

///////////////////////////////////////////////////////////////////////////////
// Values

bool KernelBuilder::LiteralValue( std::string_view source, Oop& value )
{
	// The forms of literal that need no compiler. Answers false for any other.
	if( source == "nil" || source == "true" || source == "false" ) {
		value = ToOop( source == "nil" ? Pointers.Nil : source == "true" ? Pointers.True : Pointers.False );
		return true;
	}
	if( source.size() >= 2 && source.front() == '\'' && source.back() == '\'' ) {
		value = NewString( Unquote( source ) );
		return true;
	}
	return IntegerValue( source, value );
}

bool KernelBuilder::IntegerValue( std::string_view source, Oop& value )
{
	// An integer literal with an optional sign and radix (16r7FFF), that fits
	// in a SmallInteger
	bool negative = !source.empty() && source.front() == '-';
	if( negative )
		source.remove_prefix( 1 );
	int radix = 10;
	if( size_t r = source.find( 'r' ); r != std::string_view::npos ) {
		auto [ end, error ] = std::from_chars( source.data(), source.data() + r, radix );
		if( error != std::errc() || end != source.data() + r || radix < 2 || radix > 36 )
			return false;
		source.remove_prefix( r + 1 );
		if( !negative && !source.empty() && source.front() == '-' ) {
			negative = true;
			source.remove_prefix( 1 );
		}
	}
	if( source.empty() )
		return false;
	// Smalltalk writes the digits above 9 in capitals only
	if( std::any_of( source.begin(), source.end(), []( char ch ) { return ch >= 'a' && ch <= 'z'; } ) )
		return false;
	uint64_t magnitude;
	auto [ end, error ] = std::from_chars( source.data(), source.data() + source.size(), magnitude, radix );
	if( error != std::errc() || end != source.data() + source.size() )
		return false;
	if( magnitude > static_cast<uint64_t>( MaxSmallInteger ) + ( negative ? 1 : 0 ) )
		return false;
	const SmallInteger integer = negative ? static_cast<SmallInteger>( 0 - magnitude ) : static_cast<SmallInteger>( magnitude );
	value = IntegerObjectOf( integer );
	return true;
}

BehaviorOte* KernelBuilder::ClassNamed( std::string_view name ) const
{
	auto found = m_classIndex.find( name );
	return found == m_classIndex.end() ? nullptr : reinterpret_cast<BehaviorOte*>( m_classes[ found->second ].classOte );
}

///////////////////////////////////////////////////////////////////////////////
// References

void KernelBuilder::CountReferences()
{
	// As MemoryChecker counts them: each object's class and each of its fields.
	// The permanent objects keep their sticky counts.
	const size_t size = ObjectTable::Size();
	for( size_t i = ObjectTable::NumPermanent; i < size; i++ ) {
		Ote* ote = ObjectTable::At( i );
		if( !ote->IsFree() )
			ote->m_count = 0;
	}
	for( size_t i = 0; i < size; i++ ) {
		Ote* ote = ObjectTable::At( i );
		if( ote->IsFree() )
			continue;
		ote->m_oteClass->CountUp();
		if( ote->IsPointers() ) {
			const VariantObject* object = reinterpret_cast<PointersOte*>( ote )->m_location;
			const size_t pointers = ote->PointersSize();
			for( size_t field = 0; field < pointers; field++ )
				ObjectMemory::CountUp( object->m_fields[ field ] );
		}
	}
}

void KernelBuilder::Put( PointersOte* object, size_t index, Oop value )
{
	assert( index < object->PointersSize() );
	object->m_location->m_fields[ index ] = value;
}

void KernelBuilder::Store( PointersOte* object, size_t index, Oop value ) const
{
	assert( index < object->PointersSize() );
	if( m_isCounting )
		ObjectMemory::StorePointerWithValue( object->m_location->m_fields[ index ], value );
	else
		object->m_location->m_fields[ index ] = value;
}

size_t KernelBuilder::CheckReferenceCounts( size_t& unreferenced )
{
	// The counts as CountReferences makes them, compared with those that the
	// objects have. A count that reached the maximum stays there. While the VM
	// runs, the references from the active process's stack are counted for the
	// time being, as when it is switched out.
	const bool isRunning = Interpreter::m_registers.m_pActiveProcess != nullptr;
	if( isRunning ) {
		Interpreter::ResizeActiveProcess();
		ZeroCountTable::Empty( Interpreter::m_registers.m_stackPointer );
	}
	const size_t size = ObjectTable::Size();
	std::vector<size_t> references( size, 0 );
	for( size_t i = 0; i < size; i++ ) {
		Ote* ote = ObjectTable::At( i );
		if( ote->IsFree() )
			continue;
		references[ static_cast<size_t>( reinterpret_cast<Ote*>( ote->m_oteClass.get() ) - ObjectTable::Begin() ) ]++;
		if( ote->IsPointers() ) {
			const VariantObject* object = reinterpret_cast<PointersOte*>( ote )->m_location;
			const size_t pointers = ote->PointersSize();
			for( size_t field = 0; field < pointers; field++ ) {
				const Oop value = object->m_fields[ field ];
				if( !IsIntegerObject( value ) )
					references[ static_cast<size_t>( FromOop<Ote*>( value ) - ObjectTable::Begin() ) ]++;
			}
		}
	}
	size_t wrong = 0;
	unreferenced = 0;
	for( size_t i = ObjectTable::NumPermanent; i < size; i++ ) {
		const Ote* ote = ObjectTable::At( i );
		if( ote->IsFree() || ote->m_count == Ote::maxCount )
			continue;
		if( ote->m_count != std::min<size_t>( references[ i ], Ote::maxCount ) )
			wrong++;
		if( references[ i ] == 0 )
			unreferenced++;
	}
	if( isRunning )
		ZeroCountTable::Populate( Interpreter::m_registers.m_stackPointer );
	return wrong;
}
