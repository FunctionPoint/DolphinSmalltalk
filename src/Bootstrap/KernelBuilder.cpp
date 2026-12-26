// KernelBuilder.cpp: the kernel builder's permanent objects, classes,
// pools, Smalltalk and registry (KernelBuilder.h)
//
// The objects are made with stores that don't count references, and the counts
// are made once at the end. The hashed collections are filled as Smalltalk
// fills them: a Dictionary puts a binding at its key's hash modulo its capacity,
// and probes on from there; the Symbol table is an Array of WeakArray buckets,
// chosen by the same hash.

#include "pch.h"
#include "Ist.h"
#include "KernelBuilder.h"
#include "ConstantSpace.h"
#include "ObjectMemory.h"
#include "ObjectTable.h"
#include "StArray.h"
#include "StAssociation.h"
#include "StCharacter.h"
#include "StClassDescription.h"
#include "StHashedCollection.h"
#include "StString.h"

using namespace St;

namespace {
// The masks of an instance specification, as Smalltalk sees it (Behavior's
// class constants), and the place of the encoding of strings in it
constexpr SmallInteger SizeMask = 0xFF;
constexpr SmallInteger NonInstantiableMask = 0x200;
constexpr SmallInteger IndirectMask = 0x800;
constexpr SmallInteger VariableMask = 0x1000;
constexpr SmallInteger PointersMask = 0x2000;
constexpr SmallInteger NullTermMask = 0x4000;
constexpr int EncodingShift = 15;

// The classes whose instances are strings of an encoding other than ANSI. Their
// class-side initialize methods set it too (extraInstanceSpec:), but strings
// are made before those run.
struct EncodedClass
{
	const char* name;
	StringEncoding encoding;
};
constexpr EncodedClass EncodedClasses[] = {
	{ "Utf8String", StringEncoding::Utf8 },
	{ "Symbol", StringEncoding::Utf8 },
	{ "Utf16String", StringEncoding::Utf16 }
};

// The entries of the registry, counted from 1 as in Smalltalk (VMLibrary class>>
// initialize names them in RegistryKeys)
struct RegistryName
{
	size_t index;
	const char* name;
};

constexpr RegistryName RegisteredClasses[] = {
	{ 81, "Metaclass" },
	{ 82, "Character" },
	{ 83, "Array" },
	{ 84, "AnsiString" },
	{ 85, "Symbol" },
	{ 86, "SmallInteger" },
	{ 87, "Process" },
	{ 88, "CompiledMethod" },
	{ 89, "Context" },
	{ 90, "BlockClosure" },
	{ 91, "Message" },
	{ 92, "ByteArray" },
	{ 93, "Utf16String" },
	{ 94, "CompiledExpression" },
	{ 95, "ExternalMethod" },
	{ 96, "Float" },
	{ 97, "UndefinedObject" },
	{ 98, "VariableBinding" },
	{ 99, "Semaphore" },
	{ 100, "ExternalAddress" },
	{ 101, "ExternalHandle" },
	{ 103, "LPVOID" },
	{ 104, "Utf8String" },
	{ 107, "LargeInteger" },
	{ 108, "VARIANT" },
	{ 109, "BSTR" },
	{ 110, "DATE" },
	{ 120, "GUID" },
	{ 124, "IUnknown" },
	{ 128, "IDispatch" },
	{ 134, "BYTE" },
	{ 135, "SBYTE" },
	{ 136, "WORD" },
	{ 137, "SWORD" },
	{ 138, "DWORD" },
	{ 139, "SDWORD" },
	{ 140, "FLOAT" },
	{ 141, "DOUBLE" },
	{ 142, "VARIANT_BOOL" },
	{ 143, "CURRENCY" },
	{ 144, "DECIMAL" },
	{ 145, "LPBSTR" },
	{ 146, "ULARGE_INTEGER" },
	{ 147, "LARGE_INTEGER" }
};

constexpr RegistryName RegisteredSelectors[] = {
	{ 11, "doesNotUnderstand:" },
	{ 12, "mustBeBoolean" },
	{ 13, "cannotReturn:" },
	{ 14, "vmi:list:no:with:" },
	{ 15, "intern:cookie:" },
	{ 16, "+" },
	{ 17, "-" },
	{ 18, "<" },
	{ 19, ">" },
	{ 20, "<=" },
	{ 21, ">=" },
	{ 22, "=" },
	{ 23, "~=" },
	{ 24, "*" },
	{ 25, "/" },
	{ 26, "\\\\" },
	{ 27, "bitShift:" },
	{ 28, "//" },
	{ 29, "bitAnd:" },
	{ 30, "bitOr:" },
	{ 31, "==" },
	{ 32, "value" },
	{ 33, "value:" },
	{ 34, "class" },
	{ 35, "size" },
	{ 36, "new" },
	{ 37, "new:" },
	{ 38, "at:" },
	{ 39, "at:put:" },
	{ 40, "value:value:" },
	{ 41, "basicNew:" },
	{ 42, "basicClass" },
	{ 43, "basicSize" },
	{ 44, "basicAt:" },
	{ 45, "basicAt:put:" },
	{ 46, "isNil" },
	{ 47, "notNil" },
	{ 48, "callback:perform:cookie:" },
	{ 49, "callback:perform:with:cookie:" },
	{ 50, "callback:perform:with:with:cookie:" },
	{ 51, "callback:perform:with:with:with:cookie:" },
	{ 52, "callback:perform:withArguments:cookie:" },
	{ 54, "subclassWindow:" },
	{ 55, "instVarAt:put:" },
	{ 56, "bindingFor:" },
	{ 57, "wndProc:message:wParam:lParam:cookie:" },
	{ 58, "asNumber" },
	{ 59, "fullBindingFor:" },
	{ 60, "allInstVarNames" },
	{ 61, "understandsArithmetic" },
	{ 62, "canUnderstand:" },
	{ 63, "negative" },
	{ 64, "evaluate:for:evaluationPools:" },
	{ 66, "notificationCallback:" },
	{ 68, "callback:withArgumentsAt:cookie:" },
	{ 70, "comCallback:id:subId:withArgumentsAt:cookie:" },
	{ 71, "~~" },
	{ 72, "not" }
};

// The globals of the base package that are neither classes nor pools, which
// Smalltalk code gives their values, and its aliases
constexpr const char* KernelGlobals[] = { "Processor", "SourceFiles", "Transcript" };

struct Alias
{
	const char* name;
	const char* target;
};
constexpr Alias KernelAliases[] = { { "FloatD", "Float" }, { "FloatE", "Float" }, { "FloatQ", "Float" } };
} // namespace

KernelBuilder::KernelBuilder( const PackageDescription& base, ReadErrors& errors, std::string startup ) :
	m_base( base ),
	m_errors( errors ),
	m_symbolTable( nullptr ),
	m_smalltalk( nullptr ),
	m_isCounting( false ),
	m_method( nullptr ),
	m_compiledCount( 0 ),
	m_startup( std::move( startup ) ),
	m_isRunning( false ),
	m_guard( nullptr )
{
}

bool KernelBuilder::Build()
{
	const size_t errorCount = m_errors.Count();
	if( !OrderClasses() )
		return false;

	MakePermanentObjects();
	RegisterPermanentObjects();
	PublishRegistry();

	MakeClasses();
	if( m_errors.Count() != errorCount )
		return false;
	RegisterClasses();
	PublishRegistry();
	FixPermanentClasses();

	m_symbolTable = Array::New( SymbolTableSize );
	FillClasses();
	MakePools();
	MakeSmalltalk();
	RegisterSelectors();
	SetClassVariable( "Symbol", "Table", ToOop( m_symbolTable ) );
	SetClassVariable( "VMLibrary", "Registry", ToOop( ObjectTable::At( 0 ) ) );
	MakeSingletons();
	PublishRegistry();

	CountReferences();
	m_isCounting = true;
	CompileAll();
	ConstantSpace::MakeReadOnly();
	return m_errors.Count() == errorCount;
}

const std::vector<KernelBuilder::KernelClass>& KernelBuilder::Classes() const
{
	return m_classes;
}

const std::vector<KernelBuilder::PendingConstant>& KernelBuilder::PendingConstants() const
{
	return m_pending;
}

size_t KernelBuilder::SymbolCount() const
{
	return m_symbols.size();
}

PointersOte* KernelBuilder::Smalltalk() const
{
	return m_smalltalk;
}

ArrayOte* KernelBuilder::SymbolTable() const
{
	return m_symbolTable;
}

const std::vector<KernelBuilder::FailedStep>& KernelBuilder::FailedSteps() const
{
	return m_failedSteps;
}

bool KernelBuilder::IsStarted() const
{
	return m_isRunning;
}

size_t KernelBuilder::CompiledMethodCount() const
{
	return m_compiledCount;
}

const std::vector<KernelBuilder::DeferredMethod>& KernelBuilder::DeferredMethods() const
{
	return m_deferred;
}

///////////////////////////////////////////////////////////////////////////////
// The permanent objects

void KernelBuilder::MakePermanentObjects()
{
	uint8_t* next = reinterpret_cast<uint8_t*>( &_Pointers );
	MakePermanentObject( 0, sizeof( VmPointers ), true, false, next );
	for( size_t i = 1; i <= 3; i++ )
		MakePermanentObject( i, 0, true, false, next );
	MakePermanentObject( 4, 0, false, true, next );
	MakePermanentObject( 5, 2, false, true, next );
	MakePermanentObject( 6, 0, true, false, next );
	for( size_t i = 0; i < ObjectTable::NumCharacters; i++ )
		MakePermanentObject( ObjectTable::FirstCharacterIdx + i, sizeof( Character ), true, false, next );

	const Oop nil = ToOop( ObjectTable::At( 1 ) );
	for( auto& each : _Pointers.pointers )
		each = nil;
	char* delimiter = reinterpret_cast<char*>( ObjectTable::At( 5 )->m_location );
	delimiter[ 0 ] = '\r';
	delimiter[ 1 ] = '\n';
	for( size_t i = 0; i < ObjectTable::NumCharacters; i++ ) {
		CharOte* character = reinterpret_cast<CharOte*>( ObjectTable::At( ObjectTable::FirstCharacterIdx + i ) );
		character->m_location->m_code = IntegerObjectOf( ( static_cast<SmallInteger>( StringEncoding::Ansi ) << 24 ) | static_cast<SmallInteger>( i ) );
	}
}

void KernelBuilder::MakePermanentObject( size_t index, size_t byteSize, bool isPointers, bool isNullTerminated, uint8_t*& next )
{
	// The bodies follow each other from the start of the registry, each rounded
	// up to a whole Oop; an object without bytes has none
	Ote* ote = ObjectTable::At( index );
	const size_t allocated = byteSize + ( isNullTerminated ? NullTermSize : 0 );
	ote->m_location = allocated > 0 ? reinterpret_cast<Object*>( next ) : nullptr;
	next += ObjectMemory::RoundUp( allocated, sizeof( Oop ) );

	ote->m_size = byteSize;
	ote->m_oteClass = reinterpret_cast<BehaviorOte*>( ObjectTable::At( 1 ) );
	ote->m_flagsWord = 0;
	ote->m_flags.pointer = isPointers;
	ote->m_flags.space = static_cast<space_t>( Spaces::Normal );
	if( isNullTerminated )
		ote->SetNullTerminated();
	ote->m_idHash = 0;
	ObjectMemory::MarkObject( ote );
	ote->BeSticky();
	ote->BeImmutable();
}

void KernelBuilder::FixPermanentClasses()
{
	ObjectTable::At( 0 )->m_oteClass = Pointers.ClassArray;
	ObjectTable::At( 1 )->m_oteClass = Pointers.ClassUndefinedObject;
	ObjectTable::At( 2 )->m_oteClass = ClassNamed( "True" );
	ObjectTable::At( 3 )->m_oteClass = ClassNamed( "False" );
	ObjectTable::At( 4 )->m_oteClass = Pointers.ClassAnsiString;
	ObjectTable::At( 5 )->m_oteClass = Pointers.ClassAnsiString;
	ObjectTable::At( 6 )->m_oteClass = Pointers.ClassArray;
	for( size_t i = 0; i < ObjectTable::NumCharacters; i++ )
		ObjectTable::At( ObjectTable::FirstCharacterIdx + i )->m_oteClass = Pointers.ClassCharacter;
}

///////////////////////////////////////////////////////////////////////////////
// The classes

bool KernelBuilder::OrderClasses()
{
	std::map<std::string, const ClassDefinition*, std::less<>> byName;
	for( const auto& each : m_base.classes )
		byName[ each.name ] = &each;
	std::map<std::string, bool, std::less<>> visiting;
	for( const auto& each : m_base.classes ) {
		if( !AddInOrder( each, byName, visiting ) )
			return false;
	}
	return true;
}

bool KernelBuilder::AddInOrder( const ClassDefinition& definition, std::map<std::string, const ClassDefinition*, std::less<>>& byName,
	std::map<std::string, bool, std::less<>>& visiting )
{
	if( m_classIndex.contains( definition.name ) )
		return true;
	if( visiting[ definition.name ] ) {
		Error( "the superclasses of " + definition.name + " form a circle" );
		return false;
	}
	visiting[ definition.name ] = true;
	if( !definition.superclassName.empty() ) {
		auto super = byName.find( definition.superclassName );
		if( super == byName.end() ) {
			Error( "the superclass of " + definition.name + ", " + definition.superclassName + ", isn't in the base package" );
			return false;
		}
		if( !AddInOrder( *super->second, byName, visiting ) )
			return false;
	}
	m_classIndex[ definition.name ] = m_classes.size();
	m_classes.push_back( { &definition, nullptr, nullptr, 0, 0, 0 } );
	return true;
}

void KernelBuilder::MakeClasses()
{
	// The sizes of instances, then of the classes themselves, which are the
	// instances of the metaclasses: the metaclass of a root class inherits from
	// Class
	for( auto& each : m_classes ) {
		const ClassDefinition& definition = *each.definition;
		each.fixedFields = definition.instanceVariables.size();
		if( !definition.superclassName.empty() )
			each.fixedFields += m_classes[ m_classIndex.find( definition.superclassName )->second ].fixedFields;
		if( definition.shape == ClassShape::Bytes && each.fixedFields > 0 )
			Error( definition.name + " has bytes, so it can't have named instance variables" );
		if( each.fixedFields > SizeMask )
			Error( definition.name + " has more than 255 named instance variables" );
	}
	auto classClass = m_classIndex.find( "Class" );
	auto metaclassClass = m_classIndex.find( "Metaclass" );
	if( classClass == m_classIndex.end() || metaclassClass == m_classIndex.end() ) {
		Error( "the base package must define Class and Metaclass" );
		return;
	}
	for( auto& each : m_classes ) {
		const ClassDefinition& definition = *each.definition;
		const size_t inheritedFields = definition.superclassName.empty()
			? m_classes[ classClass->second ].fixedFields
			: m_classes[ m_classIndex.find( definition.superclassName )->second ].metaFixedFields;
		each.metaFixedFields = definition.classInstanceVariables.size() + inheritedFields;
	}
	const size_t metaclassSize = m_classes[ metaclassClass->second ].fixedFields;
	if( metaclassSize < MetaClass::FixedSize || m_classes[ classClass->second ].fixedFields < Class::FixedSize ) {
		Error( "Class and Metaclass have fewer instance variables than the VM needs" );
		return;
	}

	// The objects, whose class is nil until all exist
	BehaviorOte* nil = reinterpret_cast<BehaviorOte*>( Pointers.Nil.get() );
	for( auto& each : m_classes ) {
		each.metaclassOte = reinterpret_cast<MetaClassOte*>( ObjectMemory::NewPointerObject( nil, metaclassSize ) );
		each.classOte = reinterpret_cast<ClassOte*>( ObjectMemory::NewPointerObject( nil, each.metaFixedFields ) );
	}
	BehaviorOte* metaclass = reinterpret_cast<BehaviorOte*>( m_classes[ metaclassClass->second ].classOte );
	for( auto& each : m_classes ) {
		const ClassDefinition& definition = *each.definition;
		PointersOte* classObject = AsPointers( each.classOte );
		PointersOte* metaclassObject = AsPointers( each.metaclassOte );
		each.instanceSpec = InstanceSpec( each );
		if( definition.superclassName.empty() ) {
			Put( metaclassObject, Behavior::SuperclassIndex, m_classes[ classClass->second ].classOte );
		} else {
			const KernelClass& super = m_classes[ m_classIndex.find( definition.superclassName )->second ];
			Put( classObject, Behavior::SuperclassIndex, super.classOte );
			Put( metaclassObject, Behavior::SuperclassIndex, super.metaclassOte );
		}
		Put( classObject, Behavior::InstanceSpecificationIndex, IntegerObjectOf( each.instanceSpec ) );
		Put( metaclassObject, Behavior::InstanceSpecificationIndex, IntegerObjectOf( PointersMask | static_cast<SmallInteger>( each.metaFixedFields ) ) );
		Put( metaclassObject, MetaClass::InstanceClassIndex, each.classOte );
		each.classOte->m_oteClass = reinterpret_cast<BehaviorOte*>( each.metaclassOte );
		each.metaclassOte->m_oteClass = metaclass;
	}
}

SmallInteger KernelBuilder::InstanceSpec( const KernelClass& kernelClass ) const
{
	// As ClassBuilder makes it, from the shape of the instances, and the flags
	// that the class file sets
	const ClassDefinition& definition = *kernelClass.definition;
	const SmallInteger fixedFields = static_cast<SmallInteger>( kernelClass.fixedFields );
	SmallInteger spec;
	switch( definition.shape ) {
	case ClassShape::Pointers:
		spec = PointersMask | fixedFields;
		break;
	case ClassShape::Variable:
		spec = VariableMask | PointersMask | fixedFields;
		break;
	default:
		spec = VariableMask;
		if( !definition.superclassName.empty() )
			spec |= m_classes[ m_classIndex.find( definition.superclassName )->second ].instanceSpec & ( NullTermMask | IndirectMask );
		break;
	}
	if( definition.isAbstract )
		spec |= NonInstantiableMask;
	if( definition.isIndirection )
		spec |= IndirectMask;
	if( definition.isNullTerminated )
		spec |= NullTermMask;
	for( const auto& each : EncodedClasses ) {
		if( definition.name == each.name )
			spec |= static_cast<SmallInteger>( each.encoding ) << EncodingShift;
	}
	return spec;
}

void KernelBuilder::FillClasses()
{
	for( auto& each : m_classes ) {
		FillClass( each );
		FillMetaclass( each );
	}
}

void KernelBuilder::FillClass( KernelClass& kernelClass )
{
	const ClassDefinition& definition = *kernelClass.definition;
	PointersOte* classObject = AsPointers( kernelClass.classOte );
	const size_t methodCount = static_cast<size_t>( std::count_if( m_base.methods.begin(), m_base.methods.end(), [ & ]( const MethodSource& each ) {
		return !each.isMeta && each.className == definition.name;
	} ) );
	// A class without methods has none, as in Smalltalk (Behavior>>methodDictionary)
	if( methodCount > 0 )
		Put( classObject, Behavior::MethodDictionaryIndex, NewMethodDictionary( methodCount ) );
	Put( classObject, Behavior::SubClassesIndex, NewSubclasses( kernelClass, false ) );
	Put( classObject, ClassDescription::InstanceVariablesIndex, NewStrings( definition.instanceVariables ) );
	Put( classObject, Class::NameIndex, Intern( definition.name ) );
	Put( classObject, Class::ClassPoolIndex, NewClassPool( definition ) );
	Put( classObject, Class::SharedPoolsIndex, NewSymbols( definition.poolNames ) );
	// Without a source file, a comment's source descriptor is its text, as a
	// literal (Class>>comment reads it with String class>>readFrom:)
	if( definition.comment )
		Put( classObject, Class::CommentIndex, NewString( Quote( *definition.comment ) ) );
	Put( classObject, Class::GuidIndex, NewGuid( definition ) );
}

void KernelBuilder::FillMetaclass( KernelClass& kernelClass )
{
	const ClassDefinition& definition = *kernelClass.definition;
	PointersOte* metaclassObject = AsPointers( kernelClass.metaclassOte );
	const size_t methodCount = static_cast<size_t>( std::count_if( m_base.methods.begin(), m_base.methods.end(), [ & ]( const MethodSource& each ) {
		return each.isMeta && each.className == definition.name;
	} ) );
	if( methodCount > 0 )
		Put( metaclassObject, Behavior::MethodDictionaryIndex, NewMethodDictionary( methodCount ) );
	Put( metaclassObject, Behavior::SubClassesIndex, NewSubclasses( kernelClass, true ) );
	Put( metaclassObject, ClassDescription::InstanceVariablesIndex, NewStrings( definition.classInstanceVariables ) );
}

Oop KernelBuilder::NewSubclasses( const KernelClass& kernelClass, bool isMeta )
{
	// An Array of the direct subclasses, or nil for a leaf. The metaclass of a
	// root class isn't among the subclasses of Class.
	std::vector<Oop> subclasses;
	for( const auto& each : m_classes ) {
		if( each.definition->superclassName == kernelClass.definition->name )
			subclasses.push_back( isMeta ? ToOop( each.metaclassOte ) : ToOop( each.classOte ) );
	}
	return subclasses.empty() ? ToOop( Pointers.Nil ) : ToOop( NewArray( subclasses ) );
}

Oop KernelBuilder::NewClassPool( const ClassDefinition& definition )
{
	// A PoolDictionary of the class variables, keyed by Strings, or nil. A class
	// constant's binding is immutable.
	if( definition.classVariables.empty() )
		return ToOop( Pointers.Nil );
	std::vector<VariableBindingOte*> bindings;
	for( const auto& name : definition.classVariables ) {
		VariableBindingOte* binding = NewBinding( NewString( name ), ToOop( Pointers.Nil ) );
		auto constant = std::find_if( definition.constants.begin(), definition.constants.end(), [ & ]( const ClassConstant& each ) {
			return each.name == name;
		} );
		if( constant != definition.constants.end() ) {
			Oop value;
			if( LiteralValue( constant->value, value ) )
				binding->m_location->m_value = value;
			else
				m_pending.push_back( { definition.name, name, constant->value, binding } );
			binding->BeImmutable();
		}
		bindings.push_back( binding );
	}
	for( const auto& constant : definition.constants ) {
		if( std::find( definition.classVariables.begin(), definition.classVariables.end(), constant.name ) == definition.classVariables.end() )
			Error( definition.name + " has a class constant " + constant.name + " that isn't a class variable" );
	}
	return ToOop( NewDictionary( "PoolDictionary", bindings ) );
}

Oop KernelBuilder::NewGuid( const ClassDefinition& definition )
{
	if( definition.guid.empty() )
		return ToOop( Pointers.Nil );
	GUID guid;
	const std::wstring text( definition.guid.begin(), definition.guid.end() );
	if( FAILED( ::IIDFromString( text.c_str(), &guid ) ) ) {
		Error( "the GUID of " + definition.name + " isn't valid: " + definition.guid );
		return ToOop( Pointers.Nil );
	}
	BehaviorOte* guidClass = ClassNamed( definition.guidClass );
	if( guidClass == nullptr ) {
		Error( "the GUID of " + definition.name + " is of a class that isn't in the base package: " + definition.guidClass );
		return ToOop( Pointers.Nil );
	}
	BytesOte* answer = ObjectMemory::NewByteObject<false, true>( guidClass, sizeof( GUID ) );
	memcpy( answer->m_location->m_fields, &guid, sizeof( GUID ) );
	return ToOop( answer );
}

///////////////////////////////////////////////////////////////////////////////
// The registry

void KernelBuilder::RegisterPermanentObjects()
{
	_Pointers.Nil = ObjectTable::At( 1 );
	_Pointers.True = ObjectTable::At( 2 );
	_Pointers.False = ObjectTable::At( 3 );
	_Pointers.EmptyString = reinterpret_cast<AnsiStringOte*>( ObjectTable::At( 4 ) );
	_Pointers.LineDelimString = reinterpret_cast<AnsiStringOte*>( ObjectTable::At( 5 ) );
	_Pointers.EmptyArray = reinterpret_cast<ArrayOte*>( ObjectTable::At( 6 ) );
}

void KernelBuilder::RegisterClasses()
{
	for( const auto& each : RegisteredClasses ) {
		if( BehaviorOte* registered = ClassNamed( each.name ) )
			_Pointers.pointers[ each.index - 1 ] = ToOop( registered );
	}
	for( const char* required : { "Metaclass", "Character", "Array", "AnsiString", "Symbol", "Utf8String", "UndefinedObject", "VariableBinding" } ) {
		if( ClassNamed( required ) == nullptr )
			Error( std::string( "the base package must define " ) + required );
	}
}

void KernelBuilder::RegisterSelectors()
{
	for( const auto& each : RegisteredSelectors )
		_Pointers.pointers[ each.index - 1 ] = ToOop( Intern( each.name ) );
	_Pointers.SmalltalkDictionary = reinterpret_cast<Ote*>( m_smalltalk );
}

void KernelBuilder::PublishRegistry()
{
	ConstantSpace::MakeReadOnly();
	ConstantSpace::MakeWritable();
}

///////////////////////////////////////////////////////////////////////////////
// The pools and Smalltalk

void KernelBuilder::MakePools()
{
	for( const auto& pool : m_base.pools ) {
		const bool isConstant = pool.className == "PoolConstantsDictionary";
		std::vector<VariableBindingOte*> bindings;
		for( const auto& constant : pool.constants ) {
			VariableBindingOte* binding = NewBinding( NewString( constant.key ), ToOop( Pointers.Nil ) );
			Oop value = ToOop( Pointers.Nil );
			bool known = false;
			switch( constant.kind ) {
			case PoolValueKind::Number:
				known = IntegerValue( constant.value, value );
				break;
			case PoolValueKind::String:
				value = NewString( Unquote( constant.value ) );
				known = true;
				break;
			case PoolValueKind::Boolean:
				value = ToOop( constant.value == "true" ? Pointers.True : Pointers.False );
				known = true;
				break;
			default:
				break;
			}
			if( known )
				binding->m_location->m_value = value;
			else
				m_pending.push_back( { pool.name, constant.key, constant.value, binding } );
			if( isConstant )
				binding->BeImmutable();
			bindings.push_back( binding );
		}
		PointersOte* dictionary = NewDictionary( pool.className, bindings );
		if( dictionary == nullptr )
			continue;
		if( isConstant )
			Put( dictionary, SetBase::FixedSize, Intern( pool.name ) );
		m_globals.push_back( { pool.name, ToOop( dictionary ) } );
	}
}

void KernelBuilder::MakeSmalltalk()
{
	// The bindings are keyed by Symbols; Smalltalk's own is filled in once the
	// dictionary exists. Those of the classes are immutable.
	std::vector<VariableBindingOte*> bindings;
	VariableBindingOte* smalltalk = NewBinding( ToOop( Intern( "Smalltalk" ) ), ToOop( Pointers.Nil ) );
	bindings.push_back( smalltalk );
	for( const auto& each : m_classes ) {
		VariableBindingOte* binding = NewBinding( ToOop( Intern( each.definition->name ) ), ToOop( each.classOte ) );
		binding->BeImmutable();
		bindings.push_back( binding );
	}
	for( const auto& [ name, value ] : m_globals )
		bindings.push_back( NewBinding( ToOop( Intern( name ) ), value ) );
	for( const char* name : KernelGlobals )
		bindings.push_back( NewBinding( ToOop( Intern( name ) ), ToOop( Pointers.Nil ) ) );
	for( const auto& each : KernelAliases )
		bindings.push_back( NewBinding( ToOop( Intern( each.name ) ), ToOop( ClassNamed( each.target ) ) ) );
	m_smalltalk = NewDictionary( "SystemDictionary", bindings );
	smalltalk->m_location->m_value = ToOop( m_smalltalk );
}

void KernelBuilder::SetClassVariable( std::string_view className, std::string_view name, Oop value )
{
	auto found = m_classIndex.find( className );
	if( found == m_classIndex.end() ) {
		Error( "the base package must define " + std::string( className ) );
		return;
	}
	const Oop pool = AsPointers( m_classes[ found->second ].classOte )->m_location->m_fields[ Class::ClassPoolIndex ];
	if( !IsIntegerObject( pool ) && pool != ToOop( Pointers.Nil ) ) {
		PointersOte* dictionary = FromOop<PointersOte*>( pool );
		for( size_t i = SetBase::FixedSize; i < dictionary->PointersSize(); i++ ) {
			const Oop element = dictionary->m_location->m_fields[ i ];
			if( element == ToOop( Pointers.Nil ) )
				continue;
			VariableBindingOte* binding = FromOop<VariableBindingOte*>( element );
			const BytesOte* key = FromOop<BytesOte*>( ToOop( binding->m_location->m_key ) );
			if( std::string_view( reinterpret_cast<const char*>( key->m_location->m_fields ), key->BytesSize() ) == name ) {
				binding->m_location->m_value = value;
				return;
			}
		}
	}
	Error( std::string( className ) + " must have a class variable " + std::string( name ) );
}

void KernelBuilder::SetClassInstanceVariable( std::string_view className, std::string_view name, Oop value )
{
	// The class's fields are those of a Class, then the class instance
	// variables of its superclasses and its own, those of the superclasses first
	auto found = m_classIndex.find( className );
	if( found == m_classIndex.end() ) {
		Error( "the base package must define " + std::string( className ) );
		return;
	}
	const KernelClass& kernelClass = m_classes[ found->second ];
	std::vector<const ClassDefinition*> chain;
	for( const ClassDefinition* each = kernelClass.definition;; each = m_classes[ m_classIndex.find( each->superclassName )->second ].definition ) {
		chain.push_back( each );
		if( each->superclassName.empty() )
			break;
	}
	size_t index = m_classes[ m_classIndex.find( chain.back()->name )->second ].metaFixedFields - chain.back()->classInstanceVariables.size();
	for( auto each = chain.rbegin(); each != chain.rend(); each++ ) {
		for( const auto& variable : ( *each )->classInstanceVariables ) {
			if( variable == name ) {
				Store( AsPointers( kernelClass.classOte ), index, value );
				return;
			}
			index++;
		}
	}
	Error( std::string( className ) + " must have a class instance variable " + std::string( name ) );
}

void KernelBuilder::Error( const std::string& message )
{
	m_errors.Add( m_base.file, 0, message );
}
