// VmApi.cpp: the VM's services for the compiler (class VmApi, VmApi.h)

#include "pch.h"
#include "Ist.h"

#include "VmApi.h"

#include "Ote.h"
#include "VmPointers.h"
#include "ObjectMemory.h"
#include "Interpreter.h"
#include "Diagnostics.h"
#include "CallIn.h"
#include "VirtualMachine.h"

#include "StObject.h"
#include "StByteArray.h"
#include "StCharacter.h"
#include "StFloat.h"
#include "StInteger.h"

using namespace St;

static Oop ExternaliseRef( Oop oop )
{
#ifdef _DEBUG
	Interpreter::AddVmReference( oop );
	ObjectMemory::CountDown( oop );
#endif
	return oop;
}

// The compiler's view of an object table entry must match the VM's
static_assert( offsetof( StObjectTableEntry, location ) == offsetof( Ote, m_location ) );
static_assert( offsetof( StObjectTableEntry, oteClass ) == offsetof( Ote, m_oteClass ) );
static_assert( offsetof( StObjectTableEntry, size ) == offsetof( Ote, m_size ) );
static_assert( offsetof( StObjectTableEntry, flags ) == offsetof( Ote, m_ubFlags ) );
static_assert( StObjectTableEntry::SizeMask == Ote::SizeMask );
static_assert( StObjectTableEntry::PointersFlag == OteFlags::PointerMask );
static_assert( StObjectTableEntry::NullTerminatedFlag == OteFlags::WeakOrZMask );

// Each WellKnown index must be its entry's place in VmPointers
#define CHECK_WELL_KNOWN( name ) \
	static_assert( offsetof( VmPointers, name ) == static_cast<size_t>( WellKnown::name ) * sizeof( Oop ), "WellKnown::" #name " doesn't match VmPointers" )
CHECK_WELL_KNOWN( Nil );
CHECK_WELL_KNOWN( True );
CHECK_WELL_KNOWN( False );
CHECK_WELL_KNOWN( EmptyString );
CHECK_WELL_KNOWN( EmptyArray );
CHECK_WELL_KNOWN( EmptyBlock );
CHECK_WELL_KNOWN( EmptyDebugBlock );
CHECK_WELL_KNOWN( SmalltalkDictionary );
CHECK_WELL_KNOWN( lookupKeySymbol );
CHECK_WELL_KNOWN( asNumberSymbol );
CHECK_WELL_KNOWN( fullBindingForSymbol );
CHECK_WELL_KNOWN( allInstVarNamesSymbol );
CHECK_WELL_KNOWN( understandsArithmeticSymbol );
CHECK_WELL_KNOWN( canUnderstandSymbol );
CHECK_WELL_KNOWN( negativeSymbol );
CHECK_WELL_KNOWN( evaluateExpressionSelector );
CHECK_WELL_KNOWN( compilerNotificationCallback );
CHECK_WELL_KNOWN( ClassCharacter );
CHECK_WELL_KNOWN( ClassArray );
CHECK_WELL_KNOWN( ClassSymbol );
CHECK_WELL_KNOWN( ClassCompiledMethod );
CHECK_WELL_KNOWN( ClassBlockClosure );
CHECK_WELL_KNOWN( ClassCompiledExpression );
CHECK_WELL_KNOWN( ClassExternalMethod );
CHECK_WELL_KNOWN( ClassFloat );
CHECK_WELL_KNOWN( ClassUndefinedObject );
CHECK_WELL_KNOWN( ClassVariableBinding );
CHECK_WELL_KNOWN( ClassExternalAddress );
CHECK_WELL_KNOWN( ClassExternalHandle );
CHECK_WELL_KNOWN( ClassVARIANT );
CHECK_WELL_KNOWN( ClassIUnknown );
#undef CHECK_WELL_KNOWN

ObjectPtr VmApi::WellKnownObject( WellKnown entry )
{
	return FromOop<ObjectPtr>( Pointers.pointers[ static_cast<size_t>( entry ) ] );
}

ObjectPtr VmApi::SpecialSelector( size_t index )
{
	assert( index < NumSpecialSelectors );
	return reinterpret_cast<ObjectPtr>( Pointers.specialSelectors[ index ].get() );
}

ObjectPtr VmApi::ExSpecialSelector( size_t index )
{
	assert( index < NumExSpecialSends );
	return reinterpret_cast<ObjectPtr>( Pointers.exSpecialSelectors[ index ].get() );
}

ObjectPtr VmApi::NilPointer()
{
	return (ObjectPtr) Pointers.Nil;
}

void VmApi::AddReference( Oop objectPointer )
{
#ifdef _DEBUG
	Interpreter::AddVmReference( objectPointer );
#else
	ObjectMemory::CountUp( objectPointer );
#endif
}

void VmApi::RemoveReference( Oop objectPointer )
{
#ifdef _DEBUG
	Interpreter::RemoveVmReference( objectPointer );
#else
	ObjectMemory::CountDown( objectPointer );
#endif
}

ObjectPtr VmApi::FetchClassOf( Oop objectPointer )
{
	return (ObjectPtr) ObjectMemory::FetchClassOf( objectPointer );
}

bool VmApi::InheritsFrom( const ObjectPtr behaviorPointer, const ObjectPtr classPointer )
{
	return ObjectMemory::InheritsFrom( (const BehaviorOte*) behaviorPointer, (const BehaviorOte*) classPointer ) != 0;
}

bool VmApi::IsKindOf( Oop objectPointer, const ObjectPtr classPointer )
{
	return InheritsFrom( FetchClassOf( objectPointer ), classPointer );
}

bool VmApi::IsBehavior( Oop objectPointer )
{
	return ObjectMemory::IsBehavior( objectPointer ) != 0;
}

bool VmApi::IsAMetaclass( const ObjectPtr ote )
{
	return ObjectMemory::IsMetaclass( reinterpret_cast<Ote*>( ote ) ) != 0;
}

bool VmApi::IsAClass( const ObjectPtr ote )
{
	return IsAMetaclass( FetchClassOf( ToOop( ote ) ) );
}

Oop VmApi::Perform( Oop receiver, ObjectPtr selector )
{
	return ExternaliseRef( VirtualMachine::Current().Calls().Perform( receiver, reinterpret_cast<SymbolOte*>( selector ) ) );
}

Oop VmApi::PerformWith( Oop receiver, ObjectPtr selector, Oop arg )
{
	return ExternaliseRef( VirtualMachine::Current().Calls().PerformWith( receiver, reinterpret_cast<SymbolOte*>( selector ), arg ) );
}

Oop VmApi::PerformWithWith( Oop receiver, ObjectPtr selector, Oop arg1, Oop arg2 )
{
	return ExternaliseRef( VirtualMachine::Current().Calls().PerformWithWith( receiver, reinterpret_cast<SymbolOte*>( selector ), arg1, arg2 ) );
}

Oop VmApi::PerformWithWithWith( Oop receiver, ObjectPtr selector, Oop arg1, Oop arg2, Oop arg3 )
{
	return ExternaliseRef( VirtualMachine::Current().Calls().PerformWithWithWith( receiver, reinterpret_cast<SymbolOte*>( selector ), arg1, arg2, arg3 ) );
}

int VmApi::CallbackExceptionFilter( EXCEPTION_POINTERS* info )
{
	return CallIn::CallbackExceptionFilter( info );
}

ObjectPtr VmApi::NewObjectWithPointers( ObjectPtr classPointer, size_t size )
{
	return (ObjectPtr) ObjectMemory::NewPointerObject( reinterpret_cast<BehaviorOte*>( classPointer ), size );
}

ObjectPtr VmApi::NewByteArray( size_t length )
{
	return (ObjectPtr) ByteArray::New( length );
}

ObjectPtr VmApi::NewString( const char* sz )
{
	return (ObjectPtr) AnsiString::New( sz, strlen( sz ) );
}

ObjectPtr VmApi::NewUtf8String( const char* sz )
{
	return (ObjectPtr) Utf8String::New( sz, strlen( sz ) );
}

Oop VmApi::NewSignedInteger( int32_t value )
{
	return Integer::NewSigned32( value );
}

ObjectPtr VmApi::NewCharacter( char32_t codePoint )
{
	return (ObjectPtr) Character::NewUtf32( codePoint );
}

ObjectPtr VmApi::NewArray( size_t size )
{
	return (ObjectPtr) Array::New( size );
}

ObjectPtr VmApi::NewFloat( double value )
{
	return (ObjectPtr) Float::New( value );
}

ObjectPtr VmApi::InternSymbol( const char* name )
{
	return (ObjectPtr) VirtualMachine::Current().Calls().InternSymbol( name );
}

void VmApi::StorePointerWithValue( Oop* slot, Oop value )
{
	ObjectMemory::StorePointerWithValue( *slot, value );
}

bool VmApi::DisableAsyncGc( bool disable )
{
	return Interpreter::DisableAsyncGc( disable );
}

void VmApi::MakeImmutable( Oop oop, bool immutable )
{
	if( IsIntegerObject( oop ) )
		return;

	if( immutable )
		FromOop<Ote*>( oop )->BeImmutable();
	else
		FromOop<Ote*>( oop )->BeMutable();
}

bool VmApi::IsImmutable( Oop oop )
{
	return IsIntegerObject( oop ) || ( FromOop<Ote*>( oop )->IsImmutable() );
}

std::wstring VmApi::DebugPrintString( Oop oop )
{
	return Diagnostics::PrintString( oop );
}
