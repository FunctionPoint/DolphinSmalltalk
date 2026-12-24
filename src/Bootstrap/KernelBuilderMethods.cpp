// KernelBuilderMethods.cpp: the kernel builder compiles the methods of the base
// package and the class constants that need the compiler, and meanwhile
// answers the questions that the compiler asks Smalltalk (KernelBuilder.h)
//
// A method whose source has a compile-time expression (##( ... )) waits for
// Smalltalk, and so does one with a number that only Smalltalk reads (a
// ScaledDecimal). The answers to the compiler that are objects carry a
// reference, which the compiler removes (VmApi.h). From here on every store
// counts references, and what the compiler leaves behind is freed through the
// zero count table.

#include "pch.h"
#include "Ist.h"
#include "KernelBuilder.h"
#include "BytePrimitives.h"
#include "CompilerApi.h"
#include "ConstantSpace.h"
#include "Interpreter.h"
#include "MethodCache.h"
#include "ObjectMemory.h"
#include "ObjectTable.h"
#include "StArray.h"
#include "StAssociation.h"
#include "StBlockClosure.h"
#include "StClassDescription.h"
#include "StFloat.h"
#include "StHashedCollection.h"
#include "StLargeInteger.h"
#include "StMethod.h"
#include "StString.h"
#include "ZeroCountTable.h"

#include <algorithm>

using namespace St;

namespace {
// The codes below this are errors; from it on warnings and information
constexpr SmallInteger FirstWarningCode = 1000;

// The bit of a method header that marks a private method, in the Oop
constexpr Oop PrivateHeaderBit = 2;

std::string MethodName( const MethodSource& method )
{
	return method.className + ( method.isMeta ? " class>>" : ">>" ) + method.selector;
}

std::string_view TextOf( Oop string )
{
	const BytesOte* ote = FromOop<BytesOte*>( string );
	return std::string_view( reinterpret_cast<const char*>( ote->m_location->m_fields ), ote->BytesSize() );
}
} // namespace

void KernelBuilder::CompileAll()
{
	// The objects of the registry have sticky counts, as in a loaded image: the
	// VM makes instances of some of its classes without counting them
	ObjectMemory::AddVmRefs();
#ifdef _DEBUG
	Interpreter::InitializeVmReferenceTable();
	PublishRegistry();
#endif
	VmApi::SetServices( this );
	MakeEmptyBlocks();
	// The constants first, as the compiler inlines the values of constants
	EvaluatePendingConstants();
	CompileMethods();
	MakeFirstProcess();
	VmApi::SetServices( nullptr );
	ZeroCountTable::Reconcile();
}

///////////////////////////////////////////////////////////////////////////////
// The empty blocks, which the compiler uses for every empty clean block

void KernelBuilder::MakeEmptyBlocks()
{
	_Pointers.EmptyBlock = NewEmptyBlock( false );
	_Pointers.EmptyDebugBlock = NewEmptyBlock( true );
	PublishRegistry();
}

BlockOte* KernelBuilder::NewEmptyBlock( bool isDebug )
{
	// The block is the only literal of the expression [], and the expression's
	// source descriptor holds its text and its pools (none)
	const Oop nil = ToOop( Pointers.Nil );
	const Oop result = ToOop( CompileForEval( nil, "[]", Pointers.ClassUndefinedObject, Pointers.Nil, isDebug ? CompilerFlags::DebugMethod : CompilerFlags::Default, nil ) );
	if( result == nil ) {
		Error( "the compiler can't make the empty block" );
		return reinterpret_cast<BlockOte*>( Pointers.Nil.get() );
	}
	ObjectMemory::CountUp( result );
	PointersOte* method = FromOop<PointersOte*>( FromOop<PointersOte*>( result )->m_location->m_fields[ 0 ] );
	BlockOte* block = FromOop<BlockOte*>( method->m_location->m_fields[ CompiledMethod::LiteralStart ] );
	Store( method, CompiledMethod::SourceIndex, ToOop( NewArray( { NewString( "[]" ), nil } ) ) );
	method->BeImmutable();
	block->BeImmutable();
	block->BeSticky();
	ObjectMemory::CountDown( result );
	return block;
}

///////////////////////////////////////////////////////////////////////////////
// The methods

void KernelBuilder::CompileMethods()
{
	// Class by class, in hierarchy order, the instance side first
	std::map<std::string, std::vector<const MethodSource*>, std::less<>> byClass;
	for( const auto& each : m_base.methods )
		byClass[ each.className ].push_back( &each );
	for( const auto& each : m_base.methods ) {
		if( !m_classIndex.contains( each.className ) )
			m_errors.Add( each.file, each.line, MethodName( each ) + " is a method of a class that isn't in the base package" );
	}
	for( const auto& kernelClass : m_classes ) {
		auto methods = byClass.find( kernelClass.definition->name );
		if( methods == byClass.end() )
			continue;
		for( bool isMeta : { false, true } ) {
			for( const MethodSource* each : methods->second ) {
				if( each->isMeta == isMeta )
					CompileMethod( kernelClass, *each );
			}
		}
	}
}

void KernelBuilder::CompileMethod( const KernelClass& kernelClass, const MethodSource& method )
{
	m_method = &method;
	m_deferReason.clear();
	if( !m_isRunning && method.source.find( "##(" ) != std::string::npos ) {
		Defer( "a compile-time expression" );
	} else {
		const Oop nil = ToOop( Pointers.Nil );
		BehaviorOte* behavior = method.isMeta ? reinterpret_cast<BehaviorOte*>( kernelClass.metaclassOte ) : reinterpret_cast<BehaviorOte*>( kernelClass.classOte );
		const size_t errorCount = m_errors.Count();
		const Oop result = ToOop( CompileForClass( nil, method.source.c_str(), behavior, CompilerFlags::Default, nil ) );
		bool isCompiled = false;
		if( result != nil ) {
			ObjectMemory::CountUp( result );
			const Oop compiled = FromOop<PointersOte*>( result )->m_location->m_fields[ 0 ];
			isCompiled = compiled != nil;
			if( m_deferReason.empty() && isCompiled )
				InstallMethod( behavior, FromOop<PointersOte*>( compiled ), method );
			ObjectMemory::CountDown( result );
		}
		// The compiler reports its errors through Notify
		if( m_deferReason.empty() && !isCompiled && m_errors.Count() == errorCount )
			m_errors.Add( method.file, method.line, MethodName( method ) + " doesn't compile" );
	}
	if( !m_deferReason.empty() )
		m_deferred.push_back( { &method, m_deferReason } );
	m_method = nullptr;
}

void KernelBuilder::InstallMethod( BehaviorOte* behavior, PointersOte* method, const MethodSource& source )
{
	// As Behavior>>addSelector:withMethod: does: the selector is a Symbol, the
	// source descriptor is the text when there is no source file, and the
	// method is immutable. The categories say whether it is private.
	VariantObject* fields = method->m_location;
	if( TextOf( fields->m_fields[ CompiledMethod::SelectorIndex ] ) != source.selector ) {
		m_errors.Add( source.file, source.line, MethodName( source ) + " compiles to a method with another selector" );
		return;
	}
	SymbolOte* selector = Intern( source.selector );
	Store( method, CompiledMethod::SelectorIndex, ToOop( selector ) );
	Store( method, CompiledMethod::SourceIndex, NewString( source.source ) );
	if( std::find( source.categories.begin(), source.categories.end(), "private" ) != source.categories.end() )
		fields->m_fields[ CompiledMethod::HeaderIndex ] |= PrivateHeaderBit;
	method->BeImmutable();

	// The selectors are in the dictionary's indexed variables, the methods at
	// the same places in its Array. The place is the selector's identity hash
	// masked by the capacity, a power of 2, and probes on from there.
	PointersOte* dictionary = AsPointers( behavior->m_location->m_methodDictionary.get() );
	PointersOte* methods = FromOop<PointersOte*>( dictionary->m_location->m_fields[ MethodDictionary::MethodArrayIndex ] );
	const size_t capacity = dictionary->PointersSize() - MethodDictionary::FixedSize;
	const Oop nil = ToOop( Pointers.Nil );
	size_t index = selector->IdentityHash() & ( capacity - 1 );
	for( ;; ) {
		const Oop key = dictionary->m_location->m_fields[ MethodDictionary::FixedSize + index ];
		if( key == nil )
			break;
		if( key == ToOop( selector ) ) {
			m_errors.Add( source.file, source.line, MethodName( source ) + " is defined twice" );
			return;
		}
		index = ( index + 1 ) & ( capacity - 1 );
	}
	Store( dictionary, MethodDictionary::FixedSize + index, ToOop( selector ) );
	Store( methods, index, ToOop( method ) );
	Oop& tally = dictionary->m_location->m_fields[ SetBase::TallyIndex ];
	tally = IntegerObjectOf( IntegerValueOf( tally ) + 1 );
	m_compiledCount++;
	// Once Smalltalk runs, the VM may have cached a lookup that the method
	// changes, as Behavior>>addSelector:withMethod: knows
	if( m_isRunning )
		MethodCache::Flush();
}

///////////////////////////////////////////////////////////////////////////////
// The class and pool constants that need the compiler

void KernelBuilder::EvaluatePendingConstants()
{
	std::vector<PendingConstant> pending;
	for( const auto& each : m_pending ) {
		const Oop value = LiteralOfExpression( each.value );
		if( value == 0 ) {
			pending.push_back( each );
			continue;
		}
		Store( AsPointers( each.binding ), VariableBinding::ValueIndex, value );
		ObjectMemory::CountDown( value );
	}
	m_pending = std::move( pending );
}

Oop KernelBuilder::LiteralOfExpression( const std::string& expression )
{
	// The expression's method answers its first literal, or isn't a literal.
	// The answer has a reference, which the caller removes.
	m_deferReason.clear();
	const Oop nil = ToOop( Pointers.Nil );
	const Oop result = ToOop( CompileForEval( nil, expression.c_str(), Pointers.ClassUndefinedObject, Pointers.Nil, CompilerFlags::Default, nil ) );
	if( result == nil )
		return 0;
	ObjectMemory::CountUp( result );
	Oop answer = 0;
	const Oop compiled = FromOop<PointersOte*>( result )->m_location->m_fields[ 0 ];
	if( m_deferReason.empty() && compiled != nil ) {
		const CompiledMethod* method = FromOop<MethodOte*>( compiled )->m_location;
		if( method->m_header.primitiveIndex == PRIMITIVE_RETURN_LITERAL_ZERO ) {
			answer = method->m_aLiterals[ 0 ];
			ObjectMemory::CountUp( answer );
		}
	}
	ObjectMemory::CountDown( result );
	return answer;
}

///////////////////////////////////////////////////////////////////////////////
// Names, as Smalltalk resolves them (fullBindingFor:, bindingFor:)

Oop KernelBuilder::BindingInClass( Oop behavior, std::string_view name ) const
{
	// A metaclass answers its class's bindings. A class looks in its class
	// pool, then in its shared pools, then in its superclass.
	const Oop nil = ToOop( Pointers.Nil );
	if( behavior == nil || IsIntegerObject( behavior ) )
		return nil;
	if( ObjectMemory::IsMetaclass( FromOop<Ote*>( behavior ) ) )
		behavior = FromOop<PointersOte*>( behavior )->m_location->m_fields[ MetaClass::InstanceClassIndex ];
	while( behavior != nil ) {
		const VariantObject* fields = FromOop<PointersOte*>( behavior )->m_location;
		const Oop binding = FindBinding( fields->m_fields[ Class::ClassPoolIndex ], name );
		if( binding != nil )
			return binding;
		const Oop pools = fields->m_fields[ Class::SharedPoolsIndex ];
		if( pools != nil ) {
			const ArrayOte* poolNames = FromOop<ArrayOte*>( pools );
			for( size_t i = 0; i < poolNames->PointersSize(); i++ ) {
				const Oop pool = FindBinding( ToOop( m_smalltalk ), TextOf( poolNames->m_location->m_elements[ i ] ) );
				if( pool == nil )
					continue;
				const Oop found = FindBinding( FromOop<VariableBindingOte*>( pool )->m_location->m_value, name );
				if( found != nil )
					return found;
			}
		}
		behavior = fields->m_fields[ Behavior::SuperclassIndex ];
	}
	return nil;
}

Oop KernelBuilder::FindBinding( Oop dictionary, std::string_view name ) const
{
	// The binding of the key in a Dictionary of bindings, or nil
	const Oop nil = ToOop( Pointers.Nil );
	if( dictionary == nil || IsIntegerObject( dictionary ) || !FromOop<Ote*>( dictionary )->IsPointers() )
		return nil;
	const PointersOte* ote = FromOop<PointersOte*>( dictionary );
	const size_t fixedFields = ote->m_oteClass->m_location->FixedFields();
	if( ote->PointersSize() <= fixedFields )
		return nil;
	const size_t capacity = ote->PointersSize() - fixedFields;
	size_t index = BytePrimitives::HashBytes( reinterpret_cast<const uint8_t*>( name.data() ), name.size() ) % capacity;
	for( size_t probes = 0; probes < capacity; probes++ ) {
		const Oop element = ote->m_location->m_fields[ fixedFields + index ];
		if( element == nil )
			return nil;
		if( TextOf( ToOop( FromOop<VariableBindingOte*>( element )->m_location->m_key ) ) == name )
			return element;
		index = ( index + 1 ) % capacity;
	}
	return nil;
}

///////////////////////////////////////////////////////////////////////////////
// Numbers

Oop KernelBuilder::NewInteger( std::string_view text )
{
	// An integer literal: an optional sign, the digits, perhaps after a radix
	// (16r), and perhaps an exponent in the radix (1e6). Answers 0 for any
	// other number.
	bool negative = !text.empty() && text.front() == '-';
	if( negative )
		text.remove_prefix( 1 );
	std::vector<uint32_t> magnitude;
	auto multiplyAdd = [ & ]( uint32_t factor, uint32_t addend ) {
		uint64_t carry = addend;
		for( auto& limb : magnitude ) {
			const uint64_t product = static_cast<uint64_t>( limb ) * factor + carry;
			limb = static_cast<uint32_t>( product );
			carry = product >> 32;
		}
		if( carry != 0 )
			magnitude.push_back( static_cast<uint32_t>( carry ) );
	};
	auto readDigits = [ & ]( uint32_t radix ) {
		size_t count = 0;
		while( !text.empty() ) {
			const char ch = text.front();
			const uint32_t digit = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'A' && ch <= 'Z' ? ch - 'A' + 10 : 36;
			if( digit >= radix )
				break;
			multiplyAdd( radix, digit );
			text.remove_prefix( 1 );
			count++;
		}
		return count;
	};

	uint32_t radix = 10;
	if( readDigits( radix ) == 0 )
		return 0;
	if( !text.empty() && text.front() == 'r' ) {
		if( magnitude.size() != 1 || magnitude[ 0 ] < 2 || magnitude[ 0 ] > 36 )
			return 0;
		radix = magnitude[ 0 ];
		magnitude.clear();
		text.remove_prefix( 1 );
		if( !text.empty() && text.front() == '-' ) {
			negative = !negative;
			text.remove_prefix( 1 );
		}
		if( readDigits( radix ) == 0 )
			return 0;
	}
	if( !text.empty() && text.front() == 'e' ) {
		text.remove_prefix( 1 );
		if( !text.empty() && text.front() == '+' )
			text.remove_prefix( 1 );
		size_t exponent = 0;
		size_t digits = 0;
		while( !text.empty() && text.front() >= '0' && text.front() <= '9' && exponent < 100000 ) {
			exponent = exponent * 10 + ( text.front() - '0' );
			text.remove_prefix( 1 );
			digits++;
		}
		if( digits == 0 )
			return 0;
		for( size_t i = 0; i < exponent; i++ )
			multiplyAdd( radix, 0 );
	}
	if( !text.empty() )
		return 0;

	// In two's complement, with a limb to spare for the sign
	const size_t limbs = magnitude.size() + 1;
	LargeIntegerOte* answer = LargeInteger::NewWithLimbs( limbs );
	uint32_t* digits = answer->m_location->m_digits;
	for( size_t i = 0; i < limbs; i++ )
		digits[ i ] = i < magnitude.size() ? magnitude[ i ] : 0;
	if( negative ) {
		uint64_t carry = 1;
		for( size_t i = 0; i < limbs; i++ ) {
			const uint64_t sum = static_cast<uint64_t>( static_cast<uint32_t>( ~digits[ i ] ) ) + carry;
			digits[ i ] = static_cast<uint32_t>( sum );
			carry = sum >> 32;
		}
	}
	return LargeInteger::NormalizeIntermediateResult( answer );
}

void KernelBuilder::Defer( const std::string& reason )
{
	if( m_deferReason.empty() )
		m_deferReason = reason;
}

///////////////////////////////////////////////////////////////////////////////
// The answers of CompilerServices

ObjectPtr KernelBuilder::InternSymbol( const char* name )
{
	return reinterpret_cast<ObjectPtr>( Intern( name ) );
}

Oop KernelBuilder::FullBindingFor( Oop scope, const char* name )
{
	// A name with dots is looked up part by part from Smalltalk; any other in
	// the scope, then in Smalltalk
	const Oop nil = ToOop( Pointers.Nil );
	const std::string_view text( name );
	Oop answer = nil;
	if( text.find( '.' ) != std::string_view::npos ) {
		Oop environment = ToOop( m_smalltalk );
		size_t start = 0;
		for( ;; ) {
			const size_t dot = text.find( '.', start );
			const std::string_view part = text.substr( start, dot == std::string_view::npos ? std::string_view::npos : dot - start );
			const Oop binding = ObjectMemory::IsBehavior( environment ) ? BindingInClass( environment, part ) : FindBinding( environment, part );
			if( dot == std::string_view::npos || binding == nil ) {
				answer = binding;
				break;
			}
			environment = FromOop<VariableBindingOte*>( binding )->m_location->m_value;
			start = dot + 1;
		}
	} else {
		answer = BindingInClass( scope, text );
		if( answer == nil )
			answer = FindBinding( ToOop( m_smalltalk ), text );
	}
	VmApi::AddReference( answer );
	return answer;
}

Oop KernelBuilder::LookupKey( Oop dictionary, const char* name )
{
	const Oop answer = FindBinding( dictionary, name );
	VmApi::AddReference( answer );
	return answer;
}

Oop KernelBuilder::AtPut( Oop, const char*, Oop )
{
	// Only an interactive compilation defines variables
	const Oop nil = ToOop( Pointers.Nil );
	VmApi::AddReference( nil );
	return nil;
}

Oop KernelBuilder::AllInstVarNames( Oop behavior )
{
	// The names of the instance variables of the behavior's instances, those of
	// the superclasses first
	std::vector<Oop> chain;
	for( Oop each = behavior; each != ToOop( Pointers.Nil ); each = FromOop<PointersOte*>( each )->m_location->m_fields[ Behavior::SuperclassIndex ] )
		chain.push_back( each );
	std::vector<Oop> names;
	for( auto each = chain.rbegin(); each != chain.rend(); each++ ) {
		const Oop variables = FromOop<PointersOte*>( *each )->m_location->m_fields[ ClassDescription::InstanceVariablesIndex ];
		if( variables == ToOop( Pointers.Nil ) )
			continue;
		const ArrayOte* array = FromOop<ArrayOte*>( variables );
		names.insert( names.end(), array->m_location->m_elements, array->m_location->m_elements + array->PointersSize() );
	}
	ArrayOte* answer = Array::New( names.size() );
	for( size_t i = 0; i < names.size(); i++ )
		ObjectMemory::StorePointerWithValue( answer->m_location->m_elements[ i ], names[ i ] );
	VmApi::AddReference( ToOop( answer ) );
	return ToOop( answer );
}

bool KernelBuilder::CanUnderstand( Oop, Oop )
{
	// The compiler only asks to warn of messages that may not be understood
	return true;
}

Oop KernelBuilder::NewNumber( const char* text )
{
	Oop answer = NewInteger( text );
	if( answer != 0 ) {
		VmApi::AddReference( answer );
		return answer;
	}
	if( m_isRunning ) {
		std::string failure;
		answer = Guarded( NewString( text ), "asNumber", {}, failure );
		if( answer == 0 )
			Defer( "asNumber signals " + failure );
		if( answer != 0 ) {
			VmApi::AddReference( answer );
			ObjectMemory::CountDown( answer );
			return answer;
		}
	} else {
		Defer( std::string( "a number that only Smalltalk reads: " ) + text );
	}
	answer = ToOop( Pointers.Nil );
	VmApi::AddReference( answer );
	return answer;
}

bool KernelBuilder::UnderstandsArithmetic( Oop literal )
{
	if( IsIntegerObject( literal ) )
		return true;
	const BehaviorOte* behavior = FromOop<Ote*>( literal )->m_oteClass;
	return behavior == Pointers.ClassLargeInteger || behavior == Pointers.ClassFloat;
}

bool KernelBuilder::IsNegative( Oop number )
{
	if( IsIntegerObject( number ) )
		return IntegerValueOf( number ) < 0;
	const Ote* ote = FromOop<Ote*>( number );
	if( ote->m_oteClass == Pointers.ClassLargeInteger ) {
		const LargeIntegerOte* large = reinterpret_cast<const LargeIntegerOte*>( ote );
		return static_cast<int32_t>( large->m_location->m_digits[ LargeInteger::DigitCount( large ) - 1 ] ) < 0;
	}
	if( ote->m_oteClass == Pointers.ClassFloat )
		return reinterpret_cast<const FloatOte*>( ote )->m_location->m_fValue < 0;
	return false;
}

Oop KernelBuilder::EvaluateExpression( Oop method, const char* text, Oop context, Oop pools )
{
	// Smalltalk evaluates it once the VM runs
	Oop answer = 0;
	if( m_isRunning ) {
		std::string failure;
		answer = Guarded( method, "evaluate:for:evaluationPools:", { NewString( text ), context, pools }, failure );
		if( answer == 0 )
			Defer( "evaluate:for:evaluationPools: signals " + failure );
	} else {
		Defer( "a compile-time expression" );
	}
	if( answer == 0 ) {
		answer = ToOop( Pointers.Nil );
		ObjectMemory::CountUp( answer );
	}
	VmApi::AddReference( answer );
	ObjectMemory::CountDown( answer );
	return answer;
}

Oop KernelBuilder::Notify( Oop, Oop arguments )
{
	// The arguments are the code, the line, the range of the text, and more
	// (Compiler::Notification). An error in a method is an error of the build;
	// one in a constant leaves it for Smalltalk.
	ObjectMemory::CountUp( arguments );
	const VariantObject* fields = FromOop<PointersOte*>( arguments )->m_location;
	const SmallInteger code = IntegerValueOf( fields->m_fields[ 0 ] );
	if( code < FirstWarningCode ) {
		if( m_method == nullptr ) {
			Defer( "a compile error" );
		} else if( m_deferReason.empty() ) {
			const SmallInteger line = IntegerValueOf( fields->m_fields[ 1 ] );
			const SmallInteger start = IntegerValueOf( fields->m_fields[ 2 ] );
			const SmallInteger stop = IntegerValueOf( fields->m_fields[ 3 ] );
			std::string text;
			if( start >= 1 && stop >= start && static_cast<size_t>( stop ) <= m_method->source.size() )
				text = m_method->source.substr( start - 1, stop - start + 1 );
			m_errors.Add( m_method->file, m_method->line + static_cast<int>( line ) - 1,
				MethodName( *m_method ) + ": compile error " + std::to_string( code ) + " at '" + text + "'" );
		}
	}
	ObjectMemory::CountDown( arguments );
	const Oop nil = ToOop( Pointers.Nil );
	VmApi::AddReference( nil );
	return nil;
}
