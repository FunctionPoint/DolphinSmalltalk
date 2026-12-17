#pragma once

// OteTypes.h: the names of the Smalltalk object types: the classes in namespace
// St (StObject.h, StArray.h, ...) and, for each, the type of an object table
// entry of such an object (TypedOte<T>, Ote.h). For code that needs only the
// names, such as a header with functions that take a ProcessOte*, or an object
// that holds an OteRef<ArrayOte>. It declares and doesn't define, and includes
// nothing, so any of the VM's headers can include it. The compiler has its own
// view of the objects (ObjectLayouts.h), and doesn't use it.

template <class T>
class TypedOte;

namespace St {
class Object;
class VariantByteObject;
class VariantWordObject;
class VariantQuadObject;
class VariantObject;
class VirtualObject;

class Behavior;
class ClassDescription;
class Class;
class MetaClass;
class MethodDictionary;
class CompiledMethod;

class Array;
class ByteArray;
class String;
class AnsiString;
class Utf8String;
class Utf16String;
class Utf32String;
class Symbol;
class Character;
class Float;
class LargeInteger;
class VariableBinding;
class Message;
class WriteStream;

class BlockClosure;
class Context;
class StackFrame;
class Process;
class LinkedList;
class Semaphore;
class ProcessorScheduler;
class MemoryManager;

class ExternalStructure;
class ExternalAddress;
class ExternalHandle;
class ExternalLibrary;
} // namespace St

typedef TypedOte<St::Object> Ote;
typedef TypedOte<St::VariantByteObject> BytesOte;
typedef TypedOte<St::VariantWordObject> WordsOte;
typedef TypedOte<St::VariantQuadObject> QuadsOte;
typedef TypedOte<St::VariantObject> PointersOte;
typedef TypedOte<St::VirtualObject> VirtualOte;

typedef TypedOte<St::Behavior> BehaviorOte;
typedef TypedOte<St::ClassDescription> ClassDescriptionOte;
typedef TypedOte<St::Class> ClassOte;
typedef TypedOte<St::MetaClass> MetaClassOte;
typedef TypedOte<St::MethodDictionary> MethodDictOte;
typedef TypedOte<St::CompiledMethod> MethodOte;

typedef TypedOte<St::Array> ArrayOte;
typedef TypedOte<St::ByteArray> ByteArrayOte;
typedef TypedOte<St::String> StringOte;
typedef TypedOte<St::AnsiString> AnsiStringOte;
typedef TypedOte<St::Utf8String> Utf8StringOte;
typedef TypedOte<St::Utf16String> Utf16StringOte;
typedef TypedOte<St::Utf32String> Utf32StringOte;
typedef TypedOte<St::Symbol> SymbolOte;
typedef TypedOte<St::Character> CharOte;
typedef TypedOte<St::Float> FloatOte;
typedef TypedOte<St::LargeInteger> LargeIntegerOte;
typedef TypedOte<St::VariableBinding> VariableBindingOte;
typedef TypedOte<St::Message> MessageOte;
typedef TypedOte<St::WriteStream> WriteStreamOte;

typedef TypedOte<St::BlockClosure> BlockOte;
typedef TypedOte<St::Context> ContextOte;
typedef TypedOte<St::Process> ProcessOte;
typedef TypedOte<St::LinkedList> LinkedListOte;
typedef TypedOte<St::Semaphore> SemaphoreOte;
typedef TypedOte<St::ProcessorScheduler> SchedulerOte;
typedef TypedOte<St::MemoryManager> MemManOte;

typedef TypedOte<St::ExternalStructure> StructureOte;
typedef TypedOte<St::ExternalAddress> AddressOte;
typedef TypedOte<St::ExternalHandle> HandleOte;
typedef TypedOte<St::ExternalLibrary> LibraryOte;
