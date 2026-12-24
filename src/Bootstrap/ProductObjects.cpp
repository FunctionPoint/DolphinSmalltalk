// ProductObjects.cpp: the product in the form of Smalltalk objects
// (ProductObjects.h)
//
// Everything is an Array, a String, a SmallInteger, true, false or nil. A
// String that is a literal in the sources is of the class that the compiler
// would give it: the empty String, an AnsiString if all its characters are
// ASCII, else a Utf8String. The text of a chunk that isn't an expression, the
// source of a method or a category, is a Utf8String, as the file-in reads it.
// Names are Strings, which the image makes Symbols where it needs them.
//
// A package: name, package file (relative to the installation folder),
// paxVersion, comment, version (or nil), boot class name (or nil),
// preDeclareClassesOnLoad (or nil), class names, loose method names (each
// {class name. isMeta. selector}), global names, binary global names, global
// alias names, prerequisites, manual prerequisites (or nil), scripts (each
// {name. text}), global aliases (each {name. target}), classes, methods of the
// class files, loose methods, pools.
//
// A class: name, superclass name (or nil), shape (0 subclass:, 1
// variableSubclass:, 2 variableByteSubclass:), instance variable names,
// class variable names, pool names and class instance variable names (each a
// String of names separated by spaces), GUID (or nil), the class that makes
// the GUID (or nil), comment (or nil), categories, class constants (each
// {name. value as source}), protocols (each {name. isMeta. attributes.
// selectors}), isAbstract, isIndirection, isNullTerminated.
//
// A method: class name, isMeta, source, categories, selector.
//
// A pool: name, its class name, constants (each {key. value. kind}, with the
// value as source, or a ByteArray of an object in binary form; kind 0 number,
// 1 string, 2 Boolean, 3 binary).

#include "pch.h"
#include "Ist.h"
#include "ProductObjects.h"
#include "ObjectMemory.h"
#include "StArray.h"
#include "StByteArray.h"
#include "StString.h"

using namespace St;

ArrayOte* ProductObjects::New( const ProductDescription& product, const ReadErrors& errors )
{
	ArrayOte* answer = Array::New( 2 );
	Put( answer, 0, NewStrings( errors.Messages() ) );
	Put( answer, 1, NewArray( product.packages, NewPackage ) );
	return answer;
}

ArrayOte* ProductObjects::NewPackage( const PackageDescription& package )
{
	ArrayOte* answer = Array::New( 20 );
	Put( answer, 0, NewString( package.name ) );
	Put( answer, 1, NewString( package.file.string() ) );
	Put( answer, 2, IntegerObjectOf( package.paxVersion ) );
	Put( answer, 3, NewString( package.comment ) );
	Put( answer, 4, NewStringOrNil( package.version ) );
	Put( answer, 5, NewStringOrNil( package.bootClassName ) );
	if( package.preDeclareClassesOnLoad )
		Put( answer, 6, NewBoolean( *package.preDeclareClassesOnLoad ) );
	Put( answer, 7, NewStrings( package.classNames ) );
	Put( answer, 8, NewArray( package.methodNames, []( const LooseMethodName& name ) {
		ArrayOte* triple = Array::New( 3 );
		Put( triple, 0, NewString( name.className ) );
		Put( triple, 1, NewBoolean( name.isMeta ) );
		Put( triple, 2, NewString( name.selector ) );
		return triple;
	} ) );
	Put( answer, 9, NewStrings( package.globalNames ) );
	Put( answer, 10, NewStrings( package.binaryGlobalNames ) );
	Put( answer, 11, NewStrings( package.globalAliasNames ) );
	Put( answer, 12, NewStrings( package.prerequisites ) );
	if( !package.manualPrerequisites.empty() )
		Put( answer, 13, NewStrings( package.manualPrerequisites ) );
	Put( answer, 14, NewArray( package.scripts, []( const std::pair<std::string, std::string>& script ) {
		ArrayOte* pair = Array::New( 2 );
		Put( pair, 0, NewString( script.first ) );
		Put( pair, 1, NewString( script.second ) );
		return pair;
	} ) );
	Put( answer, 15, NewArray( package.body.aliases, []( const GlobalAlias& alias ) {
		ArrayOte* pair = Array::New( 2 );
		Put( pair, 0, NewString( alias.name ) );
		Put( pair, 1, NewString( alias.target ) );
		return pair;
	} ) );
	Put( answer, 16, NewArray( package.classes, NewClass ) );
	Put( answer, 17, NewArray( package.methods, NewMethod ) );
	Put( answer, 18, NewArray( package.body.methods, NewMethod ) );
	Put( answer, 19, NewArray( package.pools, NewPool ) );
	return answer;
}

ArrayOte* ProductObjects::NewClass( const ClassDefinition& definition )
{
	ArrayOte* answer = Array::New( 16 );
	Put( answer, 0, NewString( definition.name ) );
	Put( answer, 1, NewStringOrNil( definition.superclassName ) );
	Put( answer, 2, IntegerObjectOf( static_cast<int>( definition.shape ) ) );
	Put( answer, 3, NewString( Join( definition.instanceVariables ) ) );
	Put( answer, 4, NewString( Join( definition.classVariables ) ) );
	Put( answer, 5, NewString( Join( definition.poolNames ) ) );
	Put( answer, 6, NewString( Join( definition.classInstanceVariables ) ) );
	Put( answer, 7, NewStringOrNil( definition.guid ) );
	Put( answer, 8, NewStringOrNil( definition.guidClass ) );
	if( definition.comment )
		Put( answer, 9, NewString( *definition.comment ) );
	Put( answer, 10, NewChunkStrings( definition.categories ) );
	Put( answer, 11, NewArray( definition.constants, []( const ClassConstant& constant ) {
		ArrayOte* pair = Array::New( 2 );
		Put( pair, 0, NewString( constant.name ) );
		Put( pair, 1, NewString( constant.value ) );
		return pair;
	} ) );
	Put( answer, 12, NewArray( definition.protocols, []( const ProtocolDeclaration& protocol ) {
		ArrayOte* quad = Array::New( 4 );
		Put( quad, 0, NewString( protocol.name ) );
		Put( quad, 1, NewBoolean( protocol.isMeta ) );
		Put( quad, 2, NewStrings( protocol.attributes ) );
		Put( quad, 3, NewStrings( protocol.selectors ) );
		return quad;
	} ) );
	Put( answer, 13, NewBoolean( definition.isAbstract ) );
	Put( answer, 14, NewBoolean( definition.isIndirection ) );
	Put( answer, 15, NewBoolean( definition.isNullTerminated ) );
	return answer;
}

ArrayOte* ProductObjects::NewMethod( const MethodSource& method )
{
	ArrayOte* answer = Array::New( 5 );
	Put( answer, 0, NewString( method.className ) );
	Put( answer, 1, NewBoolean( method.isMeta ) );
	Put( answer, 2, NewChunkString( method.source ) );
	Put( answer, 3, NewChunkStrings( method.categories ) );
	Put( answer, 4, NewString( method.selector ) );
	return answer;
}

ArrayOte* ProductObjects::NewPool( const PoolDefinition& pool )
{
	ArrayOte* answer = Array::New( 3 );
	Put( answer, 0, NewString( pool.name ) );
	Put( answer, 1, NewString( pool.className ) );
	Put( answer, 2, NewArray( pool.constants, []( const PoolConstant& constant ) {
		ArrayOte* triple = Array::New( 3 );
		Put( triple, 0, NewString( constant.key ) );
		if( constant.kind == PoolValueKind::Binary )
			Put( triple, 1, ByteArray::New( constant.bytes.size(), constant.bytes.data() ) );
		else
			Put( triple, 1, NewString( constant.value ) );
		Put( triple, 2, IntegerObjectOf( static_cast<int>( constant.kind ) ) );
		return triple;
	} ) );
	return answer;
}

ArrayOte* ProductObjects::NewStrings( const std::vector<std::string>& strings )
{
	return NewArray( strings, []( const std::string& each ) { return NewString( each ); } );
}

ArrayOte* ProductObjects::NewChunkStrings( const std::vector<std::string>& strings )
{
	return NewArray( strings, []( const std::string& each ) { return NewChunkString( each ); } );
}

template <class T, class F> ArrayOte* ProductObjects::NewArray( const std::vector<T>& elements, F newElement )
{
	ArrayOte* answer = Array::New( elements.size() );
	for( size_t i = 0; i < elements.size(); i++ )
		Put( answer, i, newElement( elements[ i ] ) );
	return answer;
}

Oop ProductObjects::NewString( const std::string& text )
{
	// The classes that the compiler gives string literals
	if( text.empty() )
		return ToOop( Pointers.EmptyString );
	if( std::all_of( text.begin(), text.end(), []( char ch ) { return static_cast<unsigned char>( ch ) < 0x80; } ) )
		return ToOop( AnsiString::New( text.data(), text.size() ) );
	return ToOop( Utf8String::New( text.data(), text.size() ) );
}

Oop ProductObjects::NewChunkString( const std::string& text )
{
	return ToOop( Utf8String::New( text.data(), text.size() ) );
}

Oop ProductObjects::NewStringOrNil( const std::string& text )
{
	return text.empty() ? ToOop( Pointers.Nil ) : NewString( text );
}

Oop ProductObjects::NewBoolean( bool value )
{
	return ToOop( value ? Pointers.True : Pointers.False );
}

void ProductObjects::Put( ArrayOte* array, size_t index, Oop value )
{
	ObjectMemory::StorePointerWithValue( array->m_location->m_elements[ index ], value );
}

template <class T> void ProductObjects::Put( ArrayOte* array, size_t index, TypedOte<T>* value )
{
	Put( array, index, ToOop( value ) );
}

std::string ProductObjects::Join( const std::vector<std::string>& names )
{
	std::string answer;
	for( const auto& each : names ) {
		if( !answer.empty() )
			answer += ' ';
		answer += each;
	}
	return answer;
}
