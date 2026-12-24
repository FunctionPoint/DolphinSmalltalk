#pragma once

// KernelBuilder.h: makes the kernel objects in an empty object memory, from
// the description of the base package, and starts the VM on them
// (KernelBuilder.cpp, KernelBuilderObjects.cpp, KernelBuilderMethods.cpp and
// KernelBuilderProcess.cpp)
//
// The kernel is what the image holds before Smalltalk code runs: the
// permanent objects, the classes and metaclasses of the base package, their
// class pools, the pools, the Symbols and their table, Smalltalk, the
// registry of the objects that the VM uses directly, and the compiled methods
// of the base package. Of the singletons it makes those that the VM needs to
// start (Processor, the memory manager and the corpse), and one Process,
// whose one frame evaluates the start-up expression. What the class-side
// initialize methods make (the other singletons, class constants that are
// computed, the other processes) is left to them. While it compiles, the
// kernel builder answers the compiler's questions to Smalltalk itself
// (CompilerServices). Once the VM has started on the kernel, it compiles the
// methods with compile-time expressions, which Smalltalk evaluates.

#include "CompilerServices.h"
#include "OteTypes.h"
#include "PackageDescription.h"
#include "ReadErrors.h"

#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class KernelBuilder : public CompilerServices
{
public:
	// A class of the kernel, with its metaclass
	struct KernelClass
	{
		const ClassDefinition* definition;
		ClassOte* classOte;
		MetaClassOte* metaclassOte;
		// The number of named instance variables of the class's instances, and
		// of the class itself (those of its metaclass's instances)
		size_t fixedFields;
		size_t metaFixedFields;
		// As Smalltalk sees it (Behavior>>instanceSpec)
		SmallInteger instanceSpec;
	};

	// A constant whose value the kernel builder can't make: it waits for the
	// compiler, or for Smalltalk
	struct PendingConstant
	{
		std::string owner;
		std::string name;
		std::string value;
		VariableBindingOte* binding;
	};

	// A method that waits for Smalltalk to compile it, and why
	struct DeferredMethod
	{
		const MethodSource* method;
		std::string reason;
	};

	// A message of the start (a class-side initialize, or a start-up message)
	// that signalled an exception
	struct FailedStep
	{
		std::string message;
		std::string reason;
	};

	// The size of the Symbol table, as Symbol class>>initialize makes it
	static constexpr size_t SymbolTableSize = 3989;

	// The number of priorities of Processor, and the priority of the first
	// process (userSchedulingPriority)
	static constexpr size_t PriorityCount = 10;
	static constexpr SmallInteger FirstPriority = 5;

	// The start-up expression is the source of the method of the first
	// process's frame. Its receiver is nil.
	KernelBuilder( const PackageDescription& base, ReadErrors& errors, std::string startup );

	// Make the kernel in the object memory, which must be initialized and empty.
	// Answers false if there were errors, which are in the ReadErrors.
	bool Build();

	// Start the VM on the kernel, as after loading an image, compile the
	// methods that wait for Smalltalk, and initialize the classes. Answers false
	// if there were errors.
	// Afterwards the VM can run the first process (VirtualMachine::RunKernel).
	bool Start();
	// Whether the VM has started on the kernel
	bool IsStarted() const;

	// The classes, in hierarchy order
	const std::vector<KernelClass>& Classes() const;
	const std::vector<PendingConstant>& PendingConstants() const;
	size_t SymbolCount() const;
	PointersOte* Smalltalk() const;
	ArrayOte* SymbolTable() const;
	size_t CompiledMethodCount() const;
	const std::vector<DeferredMethod>& DeferredMethods() const;
	const std::vector<FailedStep>& FailedSteps() const;

	// Compare the reference count of each object with the references to it.
	// Answers the number of objects whose count is wrong, and sets
	// unreferenced to the number of objects that nothing refers to. Once the VM
	// has started, the references from the active process's stack count too.
	static size_t CheckReferenceCounts( size_t& unreferenced );

	// The answers of CompilerServices
	ObjectPtr InternSymbol( const char* name ) override;
	Oop FullBindingFor( Oop scope, const char* name ) override;
	Oop LookupKey( Oop dictionary, const char* name ) override;
	Oop AtPut( Oop dictionary, const char* name, Oop value ) override;
	Oop AllInstVarNames( Oop behavior ) override;
	bool CanUnderstand( Oop behavior, Oop selector ) override;
	Oop NewNumber( const char* text ) override;
	bool UnderstandsArithmetic( Oop literal ) override;
	bool IsNegative( Oop number ) override;
	Oop EvaluateExpression( Oop method, const char* text, Oop context, Oop pools ) override;
	Oop Notify( Oop compiler, Oop arguments ) override;

	// String>>hash of a String or Symbol whose characters are ASCII
	static uint32_t Hash( const Oop key );
	// The text of a string literal, without its quotes and with each doubled
	// quote single
	static std::string Unquote( std::string_view literal );
	// The string literal of a text
	static std::string Quote( std::string_view text );

private:
	// The permanent objects, at the start of the object table, with their
	// bodies in the constant space as ImageLoader puts them
	void MakePermanentObjects();
	static void MakePermanentObject( size_t index, size_t byteSize, bool isPointers, bool isNullTerminated, uint8_t*& next );
	void FixPermanentClasses();

	// The classes and metaclasses, with their superclasses, instance
	// specifications, classes and the objects that they hold
	bool OrderClasses();
	bool AddInOrder( const ClassDefinition& definition, std::map<std::string, const ClassDefinition*, std::less<>>& byName,
		std::map<std::string, bool, std::less<>>& visiting );
	void MakeClasses();
	SmallInteger InstanceSpec( const KernelClass& kernelClass ) const;
	void FillClasses();
	void FillClass( KernelClass& kernelClass );
	void FillMetaclass( KernelClass& kernelClass );
	Oop NewSubclasses( const KernelClass& kernelClass, bool isMeta );
	Oop NewClassPool( const ClassDefinition& definition );
	Oop NewGuid( const ClassDefinition& definition );

	// The registry of objects that the VM uses directly
	static void RegisterPermanentObjects();
	void RegisterClasses();
	void RegisterSelectors();
	// Copy the registry to Pointers, from which the VM reads it
	static void PublishRegistry();

	// The pools and Smalltalk
	void MakePools();
	void MakeSmalltalk();
	void SetClassVariable( std::string_view className, std::string_view name, Oop value );
	void SetClassInstanceVariable( std::string_view className, std::string_view name, Oop value );

	// New objects (KernelBuilderObjects.cpp)
	SymbolOte* Intern( std::string_view name );
	static Oop NewString( std::string_view utf8 );
	Oop NewStrings( const std::vector<std::string>& names ) const;
	Oop NewSymbols( const std::vector<std::string>& names );
	ArrayOte* NewArray( const std::vector<Oop>& elements ) const;
	static VariableBindingOte* NewBinding( Oop key, Oop value );
	PointersOte* NewDictionary( std::string_view className, const std::vector<VariableBindingOte*>& bindings );
	PointersOte* NewInstance( std::string_view className, size_t size );
	MethodDictOte* NewMethodDictionary( size_t methodCount );
	static size_t HashedCapacity( size_t count );
	static bool LiteralValue( std::string_view source, Oop& value );
	static bool IntegerValue( std::string_view source, Oop& value );
	BehaviorOte* ClassNamed( std::string_view name ) const;

	// The methods, and the class constants that need the compiler
	// (KernelBuilderMethods.cpp)
	void CompileAll();
	void MakeEmptyBlocks();
	BlockOte* NewEmptyBlock( bool isDebug );
	void CompileMethods();
	void CompileMethod( const KernelClass& kernelClass, const MethodSource& method );
	void InstallMethod( BehaviorOte* behavior, PointersOte* method, const MethodSource& source );
	void EvaluatePendingConstants();
	// The value of an expression that is a literal, or 0
	Oop LiteralOfExpression( const std::string& expression );
	Oop BindingInClass( Oop behavior, std::string_view name ) const;
	Oop FindBinding( Oop dictionary, std::string_view name ) const;
	static Oop NewInteger( std::string_view text );
	void Defer( const std::string& reason );

	// The singletons that the VM needs, and the first process
	// (KernelBuilderProcess.cpp)
	void MakeSingletons();
	PointersOte* MakeProcessor();
	void MakeMemoryManager();
	void MakeFirstProcess();
	// The methods that wait for Smalltalk, compiled once it runs
	void CompileDeferredMethods();
	// Send initialize to the classes whose metaclasses implement it, as
	// Package>>initializeClasses does
	void InitializeClasses();
	size_t Depth( const KernelClass& kernelClass ) const;
	bool Implements( BehaviorOte* behavior, SymbolOte* selector ) const;
	// Send a unary message to a class through the guard, and record whether it
	// signalled an exception
	bool SendToClass( std::string_view className, std::string_view selector );
	bool RunStep( std::string_view expression );
	// The block that sends a message and answers an Array of the result, or
	// the exception that the message signalled
	void MakeGuard();
	// Send a message through the guard. Answers the result with a reference,
	// or 0 with the description of the exception in failure.
	Oop Guarded( Oop receiver, std::string_view selector, const std::vector<Oop>& arguments, std::string& failure );
	std::string ExceptionDescription( Oop exception ) const;
	std::string StackDescription( Oop methods ) const;
	Oop ClassConstantValue( std::string_view className, std::string_view name );

	// Count all references again: the build stores without counting until the
	// compiler runs
	static void CountReferences();
	// Store with or without counting, as the build stands
	void Store( PointersOte* object, size_t index, Oop value ) const;

	static void Put( PointersOte* object, size_t index, Oop value );
	template <class T> static void Put( PointersOte* object, size_t index, TypedOte<T>* value );
	template <class T> static PointersOte* AsPointers( TypedOte<T>* ote );
	void Error( const std::string& message );

	const PackageDescription& m_base;
	ReadErrors& m_errors;
	std::vector<KernelClass> m_classes;
	std::map<std::string, size_t, std::less<>> m_classIndex;
	std::map<std::string, SymbolOte*, std::less<>> m_symbols;
	// The globals other than classes, by name
	std::vector<std::pair<std::string, Oop>> m_globals;
	std::vector<PendingConstant> m_pending;
	ArrayOte* m_symbolTable;
	PointersOte* m_smalltalk;
	// Whether stores count references
	bool m_isCounting;
	// The method being compiled, and whether it must wait for Smalltalk
	const MethodSource* m_method;
	std::string m_deferReason;
	size_t m_compiledCount;
	std::vector<DeferredMethod> m_deferred;
	std::string m_startup;
	// Whether the VM runs, so that Smalltalk can answer the compiler
	bool m_isRunning;
	BlockOte* m_guard;
	std::vector<FailedStep> m_failedSteps;
};

template <class T> void KernelBuilder::Put( PointersOte* object, size_t index, TypedOte<T>* value )
{
	Put( object, index, ToOop( value ) );
}

template <class T> PointersOte* KernelBuilder::AsPointers( TypedOte<T>* ote )
{
	return reinterpret_cast<PointersOte*>( ote );
}
