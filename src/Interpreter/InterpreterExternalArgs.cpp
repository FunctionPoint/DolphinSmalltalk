/******************************************************************************

	File: InterpreterExternalArgs.cpp

	Description:

	The Interpreter's primitives that send a message or evaluate a block with
	arguments read from memory, as callbacks and COM methods receive them. A
	descriptor gives the arguments' types (ExternalCallFormat.h). Calls in the
	other direction, to external functions, are in ExternalCalls.cpp.

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "Interpreter.h"
#include "ExternalCallFormat.h"
#include "VirtualMachine.h"
#include "CallIn.h"
using namespace ExtCall;

// Smalltalk Classes
#include "StBehavior.h"
#include "StExternal.h"
#include "StByteArray.h"
#include "StString.h"
#include "StMethod.h"
#include "StCharacter.h"
#include "StInteger.h"
#include "StFloat.h"
#include "StContext.h"
#include "StBlockClosure.h"

using namespace St;

///////////////////////////////////////////////////////////////////////////////
// Push the arguments of a callback or COM method, as the descriptor describes
// them, from lpParms. Each argument is one 8-byte slot (x64 convention):
// smaller values are in its low bytes, and structures other than those of 1,
// 2, 4 or 8 bytes (VARIANTs and GUIDs included) are passed by reference. A
// floating point argument in one of the first four positions was passed in an
// XMM register, of which the callback's entry point keeps a copy
// (CallIn::FloatArgument).

namespace {
// The bytes of a floating point argument
const void* FloatArgumentBytes( const uint8_t* slot )
{
	const double* xmm = VirtualMachine::Current().Calls().FloatArgument( slot );
	return xmm != nullptr ? static_cast<const void*>( xmm ) : slot;
}

// The bytes of a structure argument of the given size
void* StructArgumentBytes( uint8_t* slot, size_t size )
{
	return size == 1 || size == 2 || size == 4 || size == 8 ? slot : *reinterpret_cast<void**>( slot );
}
} // namespace

argcount_t Interpreter::PushArgsAt( const ExternalDescriptor* descriptor, uint8_t* lpParms )
{
	DescriptorOte* oteTypes = descriptor->m_descriptor;
	const DescriptorBytes* types = oteTypes->m_location;
	const auto argsLen = types->ArgsLen( oteTypes );
	auto i = 0u;
	for( ; i < argsLen; lpParms += sizeof( uint64_t ) ) {
		uint8_t arg = types->m_args[ i++ ];
		// Similar to primitiveDLL32Call return values, but VOID is not supported as a parameter type
		switch( ArgType( arg ) ) {
		case ArgType::Void: // Not a valid argument
			assert( FALSE );
			m_registers.PushNil();
			break;

		case ArgType::lpVoid:
			m_registers.PushNewObject( (Ote*) ExternalAddress::New( *(uint8_t**) lpParms ) );
			break;

		case ArgType::Char:
			m_registers.PushObject( (Ote*) Character::NewUtf32( *reinterpret_cast<char32_t*>( lpParms ) ) );
			break;

		case ArgType::UInt8:
			m_registers.PushSmallInteger( *lpParms );
			break;

		case ArgType::Int8:
			m_registers.PushSmallInteger( *reinterpret_cast<char*>( lpParms ) );
			break;

		case ArgType::UInt16:
			m_registers.PushSmallInteger( *reinterpret_cast<uint16_t*>( lpParms ) );
			break;

		case ArgType::Int16:
			m_registers.PushSmallInteger( *reinterpret_cast<int16_t*>( lpParms ) );
			break;

		case ArgType::UInt32:
			m_registers.PushUint32( *reinterpret_cast<uint32_t*>( lpParms ) );
			break;

		case ArgType::Int32:
		case ArgType::HResult:
		case ArgType::NTStatus:
			m_registers.PushInt32( *reinterpret_cast<int32_t*>( lpParms ) );
			break;

		case ArgType::Bool:
			m_registers.PushBool( *reinterpret_cast<BOOL*>( lpParms ) );
			break;

		case ArgType::Handle:
			m_registers.PushHandle( *reinterpret_cast<HANDLE*>( lpParms ) );
			break;

		case ArgType::Double:
			m_registers.PushFloat( *static_cast<const double*>( FloatArgumentBytes( lpParms ) ) );
			break;

		case ArgType::lpStr:
			m_registers.PushAnsiString( *reinterpret_cast<LPCSTR*>( lpParms ) );
			break;

		case ArgType::Oop:
		case ArgType::Ote:
			m_registers.Push( *reinterpret_cast<Oop*>( lpParms ) );
			break;

		case ArgType::Float:
			m_registers.PushFloat( static_cast<double>( *static_cast<const float*>( FloatArgumentBytes( lpParms ) ) ) );
			break;

		case ArgType::lppVoid:
			// Push an LPVOID* instance onto the stack
			m_registers.PushNewObject( ExternalStructure::NewPointer( Pointers.ClassLPVOID, *(uint8_t**) lpParms ) );
			break;

		case ArgType::lpwStr:
			m_registers.PushUtf16String( *reinterpret_cast<LPWSTR*>( lpParms ) );
			break;

		case ArgType::UInt64:
			m_registers.PushNewObject( Integer::NewUnsigned64( *reinterpret_cast<uint64_t*>( lpParms ) ) );
			break;

		case ArgType::Int64:
			m_registers.PushNewObject( Integer::NewSigned64( *reinterpret_cast<int64_t*>( lpParms ) ) );
			break;

		case ArgType::Bstr:
			m_registers.PushUtf16String( *reinterpret_cast<LPWSTR*>( lpParms ) );
			break;

		case ArgType::Variant:
			m_registers.PushNewObject( ExternalStructure::New( Pointers.ClassVARIANT, StructArgumentBytes( lpParms, sizeof( VARIANT ) ) ) );
			break;

		case ArgType::Date:
			m_registers.PushNewObject( ExternalStructure::New( Pointers.ClassDATE, const_cast<void*>( FloatArgumentBytes( lpParms ) ) ) );
			break;

		case ArgType::VarBool:
			m_registers.PushBool( *reinterpret_cast<VARIANT_BOOL*>( lpParms ) );
			break;

		case ArgType::Guid:
			m_registers.PushNewObject( (Ote*) ObjectMemory::NewByteObject( Pointers.ClassGUID, sizeof( GUID ), StructArgumentBytes( lpParms, sizeof( GUID ) ) ) );
			break;

		case ArgType::UIntPtr:
			m_registers.PushUintPtr( *reinterpret_cast<UINT_PTR*>( lpParms ) );
			break;

		case ArgType::IntPtr:
			m_registers.PushIntPtr( *reinterpret_cast<INT_PTR*>( lpParms ) );
			break;

		case ArgType::Struct:
		case ArgType::Struct32:
		case ArgType::Struct64: {
			arg = types->m_args[ i++ ];
			BehaviorOte* behaviorPointer = reinterpret_cast<BehaviorOte*>( descriptor->m_literals[ arg ].get() );
			m_registers.PushNewObject( ExternalStructure::New( behaviorPointer, StructArgumentBytes( lpParms, behaviorPointer->m_location->ExtraSpec() ) ) );
		} break;

		case ArgType::lpStruct: {
			arg = types->m_args[ i++ ];
			BehaviorOte* behaviorPointer = reinterpret_cast<BehaviorOte*>( descriptor->m_literals[ arg ].get() );
			m_registers.PushNewObject( ExternalStructure::NewPointer( behaviorPointer, *(uint8_t**) lpParms ) );
		} break;

		case ArgType::lppStruct: // Not a valid argument
			arg = types->m_args[ i++ ];
			m_registers.PushNewObject( ExternalStructure::NewPointer( Pointers.ClassLPVOID, *(uint8_t**) lpParms ) );
			break;

		case ArgType::ComPtr: {
			arg = types->m_args[ i++ ];
			IUnknown* punk = *(IUnknown**) lpParms;
			BehaviorOte* behaviorPointer = reinterpret_cast<BehaviorOte*>( descriptor->m_literals[ arg ].get() );
			StructureOte* oteUnknown = ExternalStructure::NewRefStruct( behaviorPointer, punk );
			if( punk != NULL ) {
				punk->AddRef();
				oteUnknown->BeFinalizable();
			}
			m_registers.PushNewObject( (Ote*) oteUnknown );
		} break;

		default:
			__assume( false );
		}
	}
	return types->m_argumentCount;
}

///////////////////////////////////////////////////////////////////////////////
//
Oop* Interpreter::PrimitivePerformWithArgsAt( Oop* const sp, primargcount_t )
{
	Oop oopDescriptor = *sp;
	if( IsIntegerObject( oopDescriptor ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter3 );
	Ote* descriptorPointer = FromOop<Ote*>( oopDescriptor );
	if( descriptorPointer->IsBytes() )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter3 );

	Oop oopSelector = *( sp - 2 );
	if( IsIntegerObject( oopSelector ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
	// TODO: Should really check that it is actually a symbol?
	SymbolOte* selectorPointer = FromOop<SymbolOte*>( oopSelector );

	// Decode the address argument
	Oop oopAddress = *( sp - 1 );
	uint8_t* lpParms;
	if( IsIntegerObject( oopAddress ) )
		lpParms = reinterpret_cast<uint8_t*>( static_cast<intptr_t>( IntegerValueOf( oopAddress ) ) );
	else {
		Ote* args = FromOop<Ote*>( oopAddress );
		if( args->IsPointers() )
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
		else
			lpParms = static_cast<uint8_t*>( ExternalAddress::Value( args ) );
	}

	// Pop the descriptor and address and the selector
	m_registers.m_stackPointer = sp - 3;

	argcount_t argCount;
	// NEW FORMAT
	ExternalDescriptor* descriptor = static_cast<ExternalDescriptor*>( descriptorPointer->m_location );
	argCount = PushArgsAt( descriptor, lpParms );

	// Now we can throw away the descriptor
	SendSelectorArgumentCount( selectorPointer, argCount );

	return PrimitiveSuccess( 0 );
}

///////////////////////////////////////////////////////////////////////////////
// N.B. THIS IS VERY SIMILAR TO PrimitiveValueWithArgs()!
Oop* Interpreter::PrimitiveValueWithArgsAt( Oop* const sp, primargcount_t )
{
	Oop oopDescriptor = *sp;
	if( IsIntegerObject( oopDescriptor ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );
	Ote* descriptorPointer = FromOop<Ote*>( oopDescriptor );
	if( descriptorPointer->IsBytes() )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter2 );

	Oop argPointer = *( sp - 1 );
	uint8_t* lpParms;
	if( IsIntegerObject( argPointer ) )
		lpParms = reinterpret_cast<uint8_t*>( static_cast<intptr_t>( IntegerValueOf( argPointer ) ) );
	else {
		Ote* args = FromOop<Ote*>( argPointer );
		if( args->IsPointers() )
			return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
		else
			lpParms = static_cast<uint8_t*>( ExternalAddress::Value( args ) );
	}

	BlockOte* oteBlock = FromOop<BlockOte*>( *( sp - 2 ) );
	assert( ObjectMemory::FetchClassOf( ToOop( oteBlock ) ) == Pointers.ClassBlockClosure );
	BlockClosure* block = oteBlock->m_location;
	const auto blockArgumentCount = block->m_info.argumentCount;

	const ExternalDescriptor* descriptor = static_cast<ExternalDescriptor*>( descriptorPointer->m_location );
	const DescriptorBytes* types = static_cast<DescriptorBytes*>( descriptor->m_descriptor->m_location );
	const auto argCount = types->m_argumentCount;

	if( argCount != blockArgumentCount )
		return Primitive::Failure( _PrimitiveFailureCode::WrongNumberOfArgs );

	// Pop off args and receiver block.
	m_registers.m_stackPointer = sp - 3;

	// Store old context details from interpreter registers
	m_registers.StoreContextRegisters();

	m_registers.Push( block->m_receiver ); // Note that this overwrites the block itself

	// BP of new frame points at first arg
	Oop* bp = m_registers.m_stackPointer + 1;

	// With new block closures, args must be on the stack immediate after receiver (i.e. at BP)
	PushArgsAt( descriptor, lpParms );

	Oop* localSp = m_registers.m_stackPointer + 1;

	const auto copiedValues = block->CopiedValuesCount( oteBlock );
	{
		for( auto i = 0u; i < copiedValues; i++ ) {
			Oop oopCopied = block->m_copiedValues[ i ];
			*localSp++ = oopCopied;
		}
	}

	const auto extraTemps = block->StackTempsCount();
	{
		const Oop nilPointer = Oop( Pointers.Nil );
		for( auto i = 0u; i < extraTemps; i++ )
			*localSp++ = nilPointer;
	}

	// Stack frame follows args...
	StackFrame* pFrame = reinterpret_cast<StackFrame*>( localSp );

	m_registers.m_stackPointer = reinterpret_cast<Oop*>( reinterpret_cast<uint8_t*>( pFrame ) + sizeof( StackFrame ) ) - 1;

	pFrame->m_caller = m_registers.ActiveFrameOop(); // This overwrites receiver in stack, ref. count used for m_base
	// We don't need to store down correct IP and SP into the frame until it is suspended,
	// but we do need to initialize the slots so they don't contain old garbage
	pFrame->m_ip = ZeroPointer;
	pFrame->m_sp = ZeroPointer;

	// The block's home may be an evaluated expression (e.g. in a workspace)
	assert( ObjectMemory::IsKindOf( ToOop( block->m_method ), Pointers.ClassCompiledMethod ) ||
			ObjectMemory::IsKindOf( ToOop( block->m_method ), Pointers.ClassCompiledExpression ) );
	pFrame->m_method = block->m_method;

	// Note that ref. count remains the same due to overwritten receiver slot
	const auto envTemps = block->EnvTempsCount();
	if( envTemps > 0 ) {
		ContextOte* oteContext = Context::New( envTemps, ToOop( block->m_outer ) );
		pFrame->m_environment = ToOop( oteContext );
		Context* context = oteContext->m_location;
		context->m_block = oteBlock;
		oteBlock->CountUp();
	} else
		pFrame->m_environment = ToOop( oteBlock );

	pFrame->m_bp = m_registers.m_pActiveProcess->IndexOf( bp );
	m_registers.m_basePointer = bp;

	CompiledMethod* pMethod = pFrame->m_method->m_location;
	m_registers.m_pMethod = pMethod;

	m_registers.m_instructionPointer = ObjectMemory::ByteAddressOfObjectContents( pMethod->m_byteCodes ) +
									   block->InitialIp() - 1;
	m_registers.m_pActiveFrame = pFrame;

	return m_registers.m_stackPointer;
}
