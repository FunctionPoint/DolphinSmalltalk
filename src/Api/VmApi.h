#pragma once

// VmApi.h: the VM's services for the compiler, the static functions of class
// VmApi (implemented in VmApi.cpp): creating objects (pointer objects such as
// compiled methods, byte arrays, strings, symbols, numbers, characters,
// arrays), inspecting and changing them (class, kind, stored pointers,
// immutability), reference counting, sending messages into Smalltalk
// (Perform...), and the well-known objects and special selectors the compiler
// needs (WellKnown). The compiler sees objects through ObjectLayouts.h, never
// through the VM's own headers, and reaches the VM only through these
// functions. It's the other half of the boundary to CompilerApi.h, through
// which the VM calls the compiler.
//
// The functions use the same default calling convention as the rest of
// Dolphin.exe (Dolphin.props).

#include "ObjectLayouts.h"

#include <windows.h>
#include <string>

// The entries of the VM's table of well-known objects (VmPointers,
// VmPointers.h) that the compiler uses, by their index in the table. The
// compiler sees the table only through these and VmApi::WellKnownObject,
// not through its layout; VmApi.cpp checks each index against VmPointers.
enum class WellKnown : size_t {
	Nil = 0,
	True = 1,
	False = 2,
	EmptyString = 3,
	EmptyArray = 5,
	EmptyBlock = 6,
	EmptyDebugBlock = 7,
	SmalltalkDictionary = 8,
	lookupKeySymbol = 55,
	asNumberSymbol = 57,
	fullBindingForSymbol = 58,
	allInstVarNamesSymbol = 59,
	understandsArithmeticSymbol = 60,
	canUnderstandSymbol = 61,
	negativeSymbol = 62,
	evaluateExpressionSelector = 63,
	compilerNotificationCallback = 65,
	ClassCharacter = 81,
	ClassArray = 82,
	ClassSymbol = 84,
	ClassCompiledMethod = 87,
	ClassBlockClosure = 89,
	ClassCompiledExpression = 93,
	ClassExternalMethod = 94,
	ClassFloat = 95,
	ClassUndefinedObject = 96,
	ClassVariableBinding = 97,
	ClassExternalAddress = 99,
	ClassExternalHandle = 100,
	ClassVARIANT = 107,
	ClassIUnknown = 123,
};

class VmApi
{
public:
	// An entry of the VM's table of well-known objects (VmPointers, VmPointers.h)
	static ObjectPtr WellKnownObject( WellKnown entry );

	// The selectors of the special send bytecodes: the table's arrays
	// specialSelectors (NumSpecialSelectors) and exSpecialSelectors
	// (NumExSpecialSends)
	static ObjectPtr SpecialSelector( size_t index );
	static ObjectPtr ExSpecialSelector( size_t index );
	static ObjectPtr NilPointer();

	// Reference counting of objects that the compiler holds on to
	static void AddReference( Oop objectPointer );
	static void RemoveReference( Oop objectPointer );

	// Classes
	static ObjectPtr FetchClassOf( Oop objectPointer );
	static bool InheritsFrom( const ObjectPtr behaviorPointer, const ObjectPtr classPointer );
	static bool IsKindOf( Oop objectPointer, const ObjectPtr classPointer );
	static bool IsBehavior( Oop objectPointer );
	static bool IsAMetaclass( const ObjectPtr ote );
	static bool IsAClass( const ObjectPtr ote );

	// Message sends into Smalltalk. These may raise the VM's callback unwind exception, so they must be called in a
	// __try block filtered by CallbackExceptionFilter.
	static Oop Perform( Oop receiver, ObjectPtr selector );
	static Oop PerformWith( Oop receiver, ObjectPtr selector, Oop arg );
	static Oop PerformWithWith( Oop receiver, ObjectPtr selector, Oop arg1, Oop arg2 );
	static Oop PerformWithWithWith( Oop receiver, ObjectPtr selector, Oop arg1, Oop arg2, Oop arg3 );
	static int CallbackExceptionFilter( EXCEPTION_POINTERS* info );

	// New objects
	static ObjectPtr NewObjectWithPointers( ObjectPtr classPointer, size_t size );
	static ObjectPtr NewByteArray( size_t length );
	// An AnsiString or a Utf8String with the characters of a null-terminated string
	static ObjectPtr NewString( const char* sz );
	static ObjectPtr NewUtf8String( const char* sz );
	static Oop NewSignedInteger( int32_t value );
	static ObjectPtr NewCharacter( char32_t codePoint );
	static ObjectPtr NewArray( size_t size );
	static ObjectPtr NewFloat( double value );
	static ObjectPtr InternSymbol( const char* name );

	// Store a reference into an object's slot, keeping the reference counts right
	static void StorePointerWithValue( Oop* slot, Oop value );

	// Switch off asynchronous garbage collection (or back on); answers whether it was switched off before
	static bool DisableAsyncGc( bool disable );

	static void MakeImmutable( Oop oop, bool immutable );
	static bool IsImmutable( Oop oop );

	// The printString of an object, for debug tracing
	static std::wstring DebugPrintString( Oop oop );
};
