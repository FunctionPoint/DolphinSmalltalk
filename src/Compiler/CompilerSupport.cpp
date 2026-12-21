// CompilerSupport.cpp: the part of class Compiler (Compiler.h) that reaches
// the VM and the image, all through VmApi (Api\VmApi.h). It gets the
// well-known objects, makes strings, symbols and the new CompiledMethod, and
// reads the text of strings. It sends messages in the image to get a class's
// instance variable names, to look up variables in pools and the Smalltalk
// dictionary (lookupKey:) and define new ones (at:put:), and to ask whether a
// class understands a selector. And it evaluates a compiled expression: one
// that only answers self, true, false, nil, a literal or a static variable is
// answered here, and any other is passed to the image to run. The functions
// that send messages can unwind (SE_VMCALLBACKUNWIND) if the image doesn't
// return normally.

#include "pch.h"
#include "Environment.h"
#include "VmApi.h"
#include "Compiler.h"

ObjectPtr Compiler::WellKnownObject( WellKnown entry ) const
{
	return VmApi::WellKnownObject( entry );
}

ObjectPtr Compiler::Nil() const
{
	return VmApi::NilPointer();
}

ObjectPtr Compiler::NewAnsiString( const char* sz ) const
{
	return VmApi::NewString( (LPCSTR) sz );
}

ObjectPtr Compiler::NewAnsiString( const std::u8string& str ) const
{
	return NewAnsiString( (LPCSTR) str.c_str() );
}

ObjectPtr Compiler::NewUtf8String( LPUTF8 sz ) const
{
	return VmApi::NewUtf8String( (LPCSTR) sz );
}

ObjectPtr Compiler::NewUtf8String( const std::u8string& str ) const
{
	return NewUtf8String( str.c_str() );
}

ObjectPtr Compiler::InternSymbol( LPUTF8 sz ) const
{
	return VmApi::InternSymbol( (LPCSTR) sz );
}

ObjectPtr Compiler::InternSymbol( const std::u8string& str ) const
{
	return InternSymbol( str.c_str() );
}

// The text of a Smalltalk string (or symbol), or an empty string for nil
std::u8string Compiler::GetString( ObjectPtr stringPointer )
{
	if( stringPointer == Nil() )
		return std::u8string();

	_ASSERTE( IsAString( stringPointer ) );
	return std::u8string( reinterpret_cast<const char8_t*>( FetchBytesOf( stringPointer ) ), FetchByteLengthOf( stringPointer ) );
}

ObjectPtr Compiler::NewCompiledMethod( ObjectPtr classPointer, size_t numBytes, const StMethodHeader& hdr )
{
	//_ASSERTE(ObjectMemory::InheritsFrom(classPointer, WellKnownObject( WellKnown::ClassCompiledMethod )));
	// Note we subtract

	// Deduct dummy literal frame entry (arrays cannot be zero sized in IDL)
	//			-sizeof(ObjectHeader)
	// Deduct size of head which NewObjectWithPointers includes implicitly
	size_t size = ( ( sizeof( StCompiledMethod ) - sizeof( Oop ) ) / sizeof( Oop ) ) + LiteralCount();
	ObjectPtr methodPointer = VmApi::NewObjectWithPointers( classPointer, size );
	StCompiledMethod* method = reinterpret_cast<StCompiledMethod*>( GetObj( methodPointer ) );
	ObjectPtr bytes = VmApi::NewByteArray( numBytes );
	VmApi::StorePointerWithValue( (Oop*) &method->byteCodes, ToOop( bytes ) );

	*reinterpret_cast<Oop*>( &method->header ) = IntegerObjectOf( 0 );
	method->header = hdr;

	return methodPointer;
}

//==============
// InstVarNamesOf
//==============
// Returns an Array of instance variable names of anObject.
// Used by Compiler to get context for compilation of a method or expression
//

// N.B. Result has artificially elevated ref. count
ObjectPtr Compiler::InstVarNamesOf( ObjectPtr aBehavior ) // throws SE_VMCALLBACKUNWIND
{
	if( !VmApi::IsBehavior( ToOop( aBehavior ) ) )
		return VmApi::NilPointer();

	_ASSERTE( WellKnownObject( WellKnown::allInstVarNamesSymbol ) != VmApi::NilPointer() );
	return FromOop<ObjectPtr>( VmApi::Perform( ToOop( aBehavior ), WellKnownObject( WellKnown::allInstVarNamesSymbol ) ) );
}

// Ditto on the ref. count front
ObjectPtr Compiler::FindDictVariable( ObjectPtr dict, const std::u8string& name ) // throws SE_VMCALLBACKUNWIND
{
	// Finds the given name as a shared global.
	// To locate the appropriate binding for the variable we'll have to run
	// some Smalltalk (dict lookupKey: aString)
	//
	_ASSERTE( !IsIntegerObject( ToOop( dict ) ) );
	Oop stringPointer = ToOop( NewUtf8String( name ) );
	return FromOop<ObjectPtr>( VmApi::PerformWith( ToOop( dict ), WellKnownObject( WellKnown::lookupKeySymbol ), stringPointer ) );
}

// Ditto on the ref. count front **?**
ObjectPtr Compiler::DictAtPut( ObjectPtr dict, const std::u8string& name, Oop value ) // throws SE_VMCALLBACKUNWIND
{
	ObjectPtr atPutSelector = InternSymbol( ( LPUTF8 ) "at:put:" );

	// SystemDictionary will convert String to Symbol in #at:put:
	_ASSERTE( !IsIntegerObject( ToOop( dict ) ) );
	ObjectPtr symbolPointer = NewUtf8String( name );
	return FromOop<ObjectPtr>( VmApi::PerformWithWith( ToOop( dict ), atPutSelector, ToOop( symbolPointer ), value ) );
}

bool Compiler::CanUnderstand( ObjectPtr oteBehavior, ObjectPtr oteSelector )
{
	return ( FromOop<ObjectPtr>( VmApi::PerformWith( ToOop( oteBehavior ), WellKnownObject( WellKnown::canUnderstandSymbol ), ToOop( oteSelector ) ) ) ) == WellKnownObject( WellKnown::True );
}

///////////////////////////////////////////////////////////////////////////////

Oop Compiler::EvaluateExpression( LPUTF8 text, ObjectPtr oteMethod, Oop contextOop, ObjectPtr pools )
{
	StCompiledMethod& exprMethod = *(StCompiledMethod*) GetObj( oteMethod );
	auto primitive = exprMethod.header.primitiveIndex;
	Oop result;
	// As an optimization avoid calling back into Smalltalk if we the expression is of simple form, e.g. a class ref
	switch( primitive ) {
	case PRIMITIVE_RETURN_SELF:
		result = contextOop;
		break;
	case PRIMITIVE_RETURN_TRUE:
		return ToOop( WellKnownObject( WellKnown::True ) );
	case PRIMITIVE_RETURN_FALSE:
		return ToOop( WellKnownObject( WellKnown::False ) );
	case PRIMITIVE_RETURN_NIL:
		return ToOop( Nil() );
	case PRIMITIVE_RETURN_LITERAL_ZERO:
		result = exprMethod.aLiterals[ 0 ];
		break;
	case PRIMITIVE_RETURN_STATIC_ZERO:
		result = reinterpret_cast<StVariableBinding*>( GetObj( FromOop<ObjectPtr>( exprMethod.aLiterals[ 0 ] ) ) )->value;
		break;
	default:
		return VmApi::PerformWithWithWith( ToOop( oteMethod ), WellKnownObject( WellKnown::evaluateExpressionSelector ), ToOop( NewUtf8String( text ) ), contextOop, ToOop( pools ) );
	}

	VmApi::AddReference( result );

	return result;
}

///////////////////////////////////////////////////////////////////////////////
// The return value has the correct ref. count - i.e. it is not
// artificially increased

ObjectPtr Compiler::FindGlobal( const std::u8string& name )
{
	ObjectPtr ote = FindDictVariable( WellKnownObject( WellKnown::SmalltalkDictionary ), name );
	if( ote != VmApi::NilPointer() ) {
		// Smalltalk does actually contain bindings, so the binding wont go away
		VmApi::RemoveReference( ToOop( ote ) );
		StVariableBinding* var = reinterpret_cast<StVariableBinding*>( GetObj( ote ) );
		ote = FromOop<ObjectPtr>( var->value );
	}
	return ote;
}

