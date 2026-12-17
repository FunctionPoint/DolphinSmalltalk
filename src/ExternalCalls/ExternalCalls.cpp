/******************************************************************************

	File: ExternalCalls.cpp

	Description:

	Calling external functions (class ExternalCalls, ExternalCalls.h): functions
	in DLLs (DllCall), virtual functions of C++ and COM objects (VirtualCall),
	and the overlapped variant run on a separate thread (CallOverlapped, used by
	OverlappedCall.cpp). The arguments on the Smalltalk stack are converted
	according to the method's descriptor (ExtCall::ArgType), the
	function is called through libffi (FfiCall.cpp), and the result is converted
	back to an object. The conversion rules and failure codes are those of the
	original assembler version.

	No heap memory is used for the call: an external call can be abandoned by a
	Win32 exception (a fault in the called function, or a callback that
	unwinds), which skips C++ destructors, so the converted arguments are on the
	stack (_alloca).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "Interpreter.h"
#include "OtePools.h"
#include "ExternalCalls.h"
#include "ExternalCallFormat.h"
#include "OverlappedCall.h"
#include "ProcAddressCache.h"
#include "ProcessScheduler.h"
#include "ObjectPrinter.h"
#include "FfiCall.h"
#include "VirtualMachine.h"

// Smalltalk classes
#include "StBehavior.h"
#include "StExternal.h"
#include "StByteArray.h"
#include "StString.h"
#include "StMethod.h"
#include "StCharacter.h"
#include "StLargeInteger.h"
#include "StFloat.h"

using namespace St;

using namespace ExtCall;

namespace {

constexpr char32_t MaxUcsChar = 0x10FFFF;

// The value of one converted argument; FfiCall::Arg::value points at it (or, for structures, at their bytes)
union ArgValue {
	uint32_t u32;
	uintptr_t ptr;
	uint64_t u64;
	float f;
	double d;
};

// Byte objects reached through an argument: either the object itself, or the first instance variable of a pointer
// object (an ExternalStructure and its contents). Answers nullptr if neither.
Ote* StructureBytes( Ote* ote )
{
	if( !ote->IsPointers() )
		return ote;
	if( ote->Size() < sizeof( Oop ) )
		return nullptr;
	Oop contents = ToOop( reinterpret_cast<ExternalStructure*>( ote->m_location )->m_contents );
	if( IsIntegerObject( contents ) || FromOop<Ote*>( contents )->IsPointers() )
		return nullptr;
	return FromOop<Ote*>( contents );
}

// The address of the bytes of a byte object, following the pointer for indirection classes (such as ExternalAddress)
void* BytesAddress( Ote* oteBytes )
{
	return oteBytes->m_oteClass->m_location->IsIndirect() ? ExternalAddress::Value( oteBytes ) : oteBytes->m_location;
}

bool IsNil( Oop oop )
{
	return oop == ToOop( Pointers.Nil );
}

// Answer a new BSTR from the specified UTF16 string
AddressOte* NewBstr( const char16_t* pChars, size_t len )
{
	if( len == 0 )
		return ExternalAddress::New( Pointers.ClassBSTR, nullptr );
	AddressOte* resultPointer = ExternalAddress::New( Pointers.ClassBSTR, ::SysAllocStringLen( reinterpret_cast<const OLECHAR*>( pChars ), static_cast<UINT>( len ) ) );
	resultPointer->BeFinalizable();
	return resultPointer;
}

// Answer a new BSTR converted from a byte string with the specified encoding
template <codepage_t CP, class TChar>
AddressOte* NewBstr( const TChar* psz, size_t cch )
{
	const UINT cp = CP == CP_ACP ? VirtualMachine::Current().Characters().AnsiCodePage() : CP;
	int cwch = static_cast<int>( cch * 2 );
	char16_t* buf = reinterpret_cast<char16_t*>( _malloca( cwch * 2 ) );
	cwch = ::MultiByteToWideChar( cp, 0, reinterpret_cast<LPCCH>( psz ), static_cast<int>( cch ), reinterpret_cast<LPWSTR>( buf ), cwch );
	AddressOte* bstr = NewBstr( buf, cwch );
	_freea( buf );
	return bstr;
}

// Answer a new BSTR with the characters of a string object, or nullptr if it
// isn't a string or is a UTF-32 one
AddressOte* NewBstr( Ote* ote )
{
	if( ote->IsNullTerminated() ) {
		StringClass* strClass = reinterpret_cast<StringClass*>( ote->m_oteClass->m_location );
		switch( strClass->Encoding() ) {
		case StringEncoding::Ansi:
			return NewBstr<CP_ACP, AnsiString::CodeUnit>( reinterpret_cast<AnsiStringOte*>( ote )->m_location->m_characters, ote->Size() );
		case StringEncoding::Utf8:
			return NewBstr<CP_UTF8, Utf8String::CodeUnit>( reinterpret_cast<Utf8StringOte*>( ote )->m_location->m_characters, ote->Size() );
		case StringEncoding::Utf16:
			return NewBstr( reinterpret_cast<Utf16StringOte*>( ote )->m_location->m_characters, ote->Size() / sizeof( Utf16String::CodeUnit ) );
		case StringEncoding::Utf32:
			return nullptr;

		default:
			// Unrecognised encoding
			__assume( false );
			break;
		}
	}

	return nullptr;
}

// The failure code for an argument that can't be converted, from the index of its type in the descriptor
Oop* ArgumentFailure( ptrdiff_t index )
{
	if( index >= 12 )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter );
	return Primitive::Failure( static_cast<_PrimitiveFailureCode>( static_cast<SmallInteger>( _PrimitiveFailureCode::InvalidParameter1 ) + index * 2 ) );
}

// Store a 32-bit integer from a byte object of exactly 4 bytes (such as a 32-bit LargeInteger), or nil as 0
bool DwordFromBytes( Ote* ote, uint32_t& value )
{
	if( ote->IsPointers() ) {
		value = 0;
		return IsNil( ToOop( ote ) );
	}
	if( ote->Size() != sizeof( uint32_t ) )
		return false;
	value = *reinterpret_cast<uint32_t*>( ote->m_location );
	return true;
}

// As DwordFromBytes, but also accepts 8 bytes whose top 4 are zero (positive LargeIntegers up to 32 bits)
bool UnsignedDwordFromBytes( Ote* ote, uint32_t& value )
{
	if( ote->IsPointers() ) {
		value = 0;
		return IsNil( ToOop( ote ) );
	}
	const uint32_t* digits = reinterpret_cast<uint32_t*>( ote->m_location );
	const size_t size = ote->Size();
	if( size == sizeof( uint64_t ) && digits[ 1 ] != 0 )
		return false;
	if( size != sizeof( uint32_t ) && size != sizeof( uint64_t ) )
		return false;
	value = digits[ 0 ];
	return true;
}

// A pointer-sized integer from a byte object: 4 bytes sign extended (such as a
// LargeInteger of one limb or a DwordBytes), 8 bytes, and if unsigned values are
// allowed 12 bytes whose top 4 are zero (positive LargeIntegers up to 64 bits);
// or nil as 0
bool IntPtrFromBytes( Ote* ote, bool allowUnsigned, uint64_t& value )
{
	if( ote->IsPointers() ) {
		value = 0;
		return IsNil( ToOop( ote ) );
	}
	const uint32_t* digits = reinterpret_cast<uint32_t*>( ote->m_location );
	switch( ote->Size() ) {
	case sizeof( uint32_t ):
		value = static_cast<uint64_t>( static_cast<int64_t>( static_cast<int32_t>( digits[ 0 ] ) ) );
		return true;
	case sizeof( uint64_t ) + sizeof( uint32_t ):
		if( !allowUnsigned || digits[ 2 ] != 0 )
			return false;
		// Fall through
	case sizeof( uint64_t ):
		value = static_cast<uint64_t>( digits[ 0 ] ) | ( static_cast<uint64_t>( digits[ 1 ] ) << 32 );
		return true;
	default:
		return false;
	}
}

// A Character's code point, or a SmallInteger, if not above max (as unsigned, so negative integers fail)
bool CodeUnit( Oop arg, uint32_t max, uint32_t& value )
{
	if( IsIntegerObject( arg ) )
		value = static_cast<uint32_t>( IntegerValueOf( arg ) );
	else {
		Ote* ote = FromOop<Ote*>( arg );
		if( ote->m_oteClass != Pointers.ClassCharacter )
			return false;
		value = reinterpret_cast<CharOte*>( ote )->m_location->CodePoint();
	}
	return value <= max;
}

// Replace an argument on the Smalltalk stack with an object converted from it (a string in another encoding, a BSTR),
// so that the new object lives as long as the call and is then freed
void ReplaceArgument( Oop* slot, Ote* converted )
{
	*slot = ToOop( converted );
	ZeroCountTable::Add( converted );
}

} // namespace

///////////////////////////////////////////////////////////////////////////////
// Convert the arguments, call the function and answer its result.
//
// The arguments are on the Smalltalk stack at context->m_stackPointer; the descriptor's argument types are processed
// from the last, at the top of the stack, to the first. argCount is the number of arguments to pop on success (not
// counting the receiver, which the result replaces). Answers the new stack pointer, or a failure code.

Oop* ExternalCalls::Call( FARPROC proc, argcount_t argCount, ExternalMethodDescriptor* descriptor, CompiledMethod* method, Registers* context, OverlappedCall* overlapped, bool isVirtual )
{
	const CallDescriptor& callDescriptor = descriptor->descriptor;
	const uint8_t* types = callDescriptor.args;
	const ArgType returnType = static_cast<ArgType>( callDescriptor.returnType );

	// At most one argument per type byte, plus the hidden pointer for a structure returned in memory
	const size_t maxArgs = callDescriptor.argsLen + 1;
	FfiCall::Arg* args = static_cast<FfiCall::Arg*>( _alloca( maxArgs * sizeof( FfiCall::Arg ) ) );
	ArgValue* values = static_cast<ArgValue*>( _alloca( maxArgs * sizeof( ArgValue ) ) );
	size_t first = maxArgs; // Arguments are filled in from the end, last argument first

	auto add = [ & ]( FfiCall::Type type, const void* value, uint32_t size ) {
		first--;
		args[ first ].type = type;
		args[ first ].size = size;
		args[ first ].value = value;
	};
	auto addValue = [ & ]( FfiCall::Type type ) -> ArgValue& {
		first--;
		args[ first ].type = type;
		args[ first ].size = 0;
		args[ first ].value = &values[ first ];
		values[ first ].u64 = 0;
		return values[ first ];
	};
	auto addU32 = [ & ]( uint32_t value ) { addValue( FfiCall::Type::UInt32 ).u32 = value; };
	auto addPointer = [ & ]( uintptr_t value ) { addValue( FfiCall::Type::Pointer ).ptr = value; };

	Oop* sp = context->m_stackPointer;
	ptrdiff_t index = callDescriptor.argsLen;
	while( --index >= 0 ) {
		Oop* slot = sp;
		const Oop arg = *sp--;
		Ote* const ote = FromOop<Ote*>( arg );
		const bool isInteger = IsIntegerObject( arg );
		const SmallInteger intValue = isInteger ? IntegerValueOf( arg ) : 0;

		switch( static_cast<ArgType>( types[ index ] ) ) {
		case ArgType::lpStruct:
		case ArgType::ComPtr:
		case static_cast<ArgType>( 43 ): // The old numbering of the typed pointer types (40-45)
		case static_cast<ArgType>( 45 ):
			index--; // Skip the class literal index (the pointer isn't checked against the class)
					 // Fall through
		case ArgType::lpVoid: {
			// Integers (an address, such as the answer of #yourAddress),
			// nil, byte objects (their address, or their contents for
			// indirection classes), and pointer objects whose first
			// instance variable is an integer or such a byte object
			if( isInteger ) {
				addPointer( static_cast<uintptr_t>( intValue ) );
				break;
			}
			Ote* bytes = ote;
			if( ote->IsPointers() ) {
				if( IsNil( arg ) ) {
					addPointer( 0 );
					break;
				}
				if( ote->Size() < sizeof( Oop ) )
					return ArgumentFailure( index );
				Oop contents = ToOop( reinterpret_cast<ExternalStructure*>( ote->m_location )->m_contents );
				if( IsIntegerObject( contents ) ) {
					addPointer( static_cast<uintptr_t>( IntegerValueOf( contents ) ) );
					break;
				}
				bytes = FromOop<Ote*>( contents );
				if( bytes->IsPointers() )
					return ArgumentFailure( index );
			}
			if( bytes->m_oteClass == Pointers.ClassLargeInteger ) {
				uint64_t value;
				if( !IntPtrFromBytes( bytes, true, value ) )
					return ArgumentFailure( index );
				addPointer( static_cast<uintptr_t>( value ) );
			} else
				addPointer( reinterpret_cast<uintptr_t>( BytesAddress( bytes ) ) );
			break;
		}

		case ArgType::Char: {
			// ANSI characters (by code point) and SmallIntegers 0..255
			uint32_t value;
			if( !CodeUnit( arg, 0xFF, value ) )
				return ArgumentFailure( index );
			addU32( value );
			break;
		}

		case ArgType::Char32: {
			// Any Character, and SmallIntegers that are Unicode code points
			uint32_t value;
			if( !CodeUnit( arg, isInteger ? MaxUcsChar : UINT32_MAX, value ) )
				return ArgumentFailure( index );
			addU32( value );
			break;
		}

		case ArgType::Char16: {
			uint32_t value;
			if( !CodeUnit( arg, 0xFFFF, value ) )
				return ArgumentFailure( index );
			addU32( value );
			break;
		}

		case ArgType::UInt8:
			if( !isInteger || static_cast<uint32_t>( intValue ) > 0xFF )
				return ArgumentFailure( index );
			addU32( static_cast<uint32_t>( intValue ) );
			break;

		case ArgType::Int8:
			if( !isInteger || intValue > 127 || intValue < -128 )
				return ArgumentFailure( index );
			addU32( static_cast<uint32_t>( intValue ) );
			break;

		case ArgType::UInt16:
			// SmallIntegers 0..65535, 2-byte objects, and nil
			if( isInteger ) {
				if( static_cast<uint32_t>( intValue ) > 0xFFFF )
					return ArgumentFailure( index );
				addU32( static_cast<uint32_t>( intValue ) );
			} else if( ote->IsPointers() ) {
				if( !IsNil( arg ) )
					return ArgumentFailure( index );
				addU32( 0 );
			} else {
				if( ote->Size() != sizeof( uint16_t ) )
					return ArgumentFailure( index );
				addU32( *reinterpret_cast<uint16_t*>( ote->m_location ) );
			}
			break;

		case ArgType::Int16:
			if( isInteger ) {
				if( intValue < -32768 || intValue > 32767 )
					return ArgumentFailure( index );
				addU32( static_cast<uint32_t>( intValue ) );
			} else if( ote->IsPointers() ) {
				if( !IsNil( arg ) )
					return ArgumentFailure( index );
				addU32( 0 );
			} else {
				if( ote->Size() != sizeof( int16_t ) )
					return ArgumentFailure( index );
				addU32( static_cast<uint32_t>( static_cast<int32_t>( *reinterpret_cast<int16_t*>( ote->m_location ) ) ) );
			}
			break;

		case ArgType::Int32:
		case ArgType::HResult:
		case ArgType::NTStatus:
		case ArgType::Errno: {
			// Any SmallInteger, 4-byte objects (such as 32-bit LargeIntegers), and nil
			uint32_t value = static_cast<uint32_t>( intValue );
			if( !isInteger && !DwordFromBytes( ote, value ) )
				return ArgumentFailure( index );
			addU32( value );
			break;
		}

		case ArgType::UInt32: {
			// As above, but also positive LargeIntegers of up to 32 bits
			uint32_t value = static_cast<uint32_t>( intValue );
			if( !isInteger && !UnsignedDwordFromBytes( ote, value ) )
				return ArgumentFailure( index );
			addU32( value );
			break;
		}

		case ArgType::IntPtr:
		case ArgType::UIntPtr:
		case ArgType::Handle: {
			// SmallIntegers (sign extended), nil, and 4- or 8-byte objects (such as LargeIntegers and
			// ExternalHandles); the unsigned types also take positive LargeIntegers of up to 64 bits
			uint64_t value = static_cast<uint64_t>( static_cast<int64_t>( intValue ) );
			if( !isInteger && !IntPtrFromBytes( ote, static_cast<ArgType>( types[ index ] ) != ArgType::IntPtr, value ) )
				return ArgumentFailure( index );
			addPointer( static_cast<uintptr_t>( value ) );
			break;
		}

		case ArgType::Bool:
		case ArgType::Bool8:
		case ArgType::VarBool:
			// SmallIntegers as they are; true as 1 (-1 for VARIANT_BOOL) and false as 0
			if( isInteger )
				addU32( static_cast<uint32_t>( intValue ) );
			else if( arg == ToOop( Pointers.True ) )
				addU32( static_cast<ArgType>( types[ index ] ) == ArgType::VarBool ? 0xFFFFFFFF : 1 );
			else if( arg == ToOop( Pointers.False ) )
				addU32( 0 );
			else
				return ArgumentFailure( index );
			break;

		case ArgType::Date:
		case ArgType::Double: {
			// SmallIntegers, Floats, and ExternalStructures whose contents hold at least 8 bytes (such as DOUBLE)
			if( isInteger ) {
				addValue( FfiCall::Type::Double ).d = static_cast<double>( intValue );
				break;
			}
			const void* bytes;
			if( ote->IsPointers() ) {
				Ote* contents = StructureBytes( ote );
				if( contents == nullptr )
					return ArgumentFailure( index );
				if( !contents->m_oteClass->m_location->IsIndirect() && contents->Size() < sizeof( double ) )
					return ArgumentFailure( index );
				bytes = BytesAddress( contents );
			} else {
				if( ote->m_oteClass != Pointers.ClassFloat )
					return ArgumentFailure( index );
				bytes = &reinterpret_cast<FloatOte*>( ote )->m_location->m_fValue;
			}
			memcpy( &addValue( FfiCall::Type::Double ).d, bytes, sizeof( double ) );
			break;
		}

		case ArgType::Float:
			// SmallIntegers and Floats (rounded to single precision, which can overflow)
			if( isInteger )
				addValue( FfiCall::Type::Float ).f = static_cast<float>( intValue );
			else if( ote->m_oteClass == Pointers.ClassFloat )
				addValue( FfiCall::Type::Float ).f = static_cast<float>( reinterpret_cast<FloatOte*>( ote )->m_location->m_fValue );
			else
				return ArgumentFailure( index );
			break;

		case ArgType::Bstr: {
			// SmallIntegers (as the pointer), nil, BSTRs and LargeIntegers (the pointer they hold), and strings, which
			// are converted to a new BSTR
			if( isInteger ) {
				addPointer( static_cast<uintptr_t>( intValue ) );
				break;
			}
			if( ote->IsPointers() ) {
				if( !IsNil( arg ) )
					return ArgumentFailure( index );
				addPointer( 0 );
				break;
			}
			Ote* bstr = ote;
			if( ote->m_oteClass != Pointers.ClassBSTR && ote->m_oteClass != Pointers.ClassLargeInteger ) {
				bstr = reinterpret_cast<Ote*>( NewBstr( ote ) );
				if( bstr == nullptr )
					return ArgumentFailure( index );
				ReplaceArgument( slot, bstr );
			}
			// The BSTR's address, in the object's 4 or 8 bytes
			addPointer( reinterpret_cast<uintptr_t>( ExternalAddress::Value( bstr ) ) );
			break;
		}

		case ArgType::lpwStr: {
			// nil, and null-terminated strings, converted to UTF-16 if they aren't already
			if( isInteger )
				return ArgumentFailure( index );
			if( ote->IsPointers() ) {
				if( !IsNil( arg ) )
					return ArgumentFailure( index );
				addPointer( 0 );
				break;
			}
			if( !ote->IsNullTerminated() )
				return ArgumentFailure( index );
			Ote* wide = ote;
			if( ote->m_oteClass != Pointers.ClassUtf16String ) {
				wide = reinterpret_cast<Ote*>( Utf16String::New( ote ) );
				ReplaceArgument( slot, wide );
			}
			addPointer( reinterpret_cast<uintptr_t>( wide->m_location ) );
			break;
		}

		case ArgType::lpStr: {
			// nil, and null-terminated byte strings (as they are) or UTF-16 strings, converted to ANSI
			if( isInteger )
				return ArgumentFailure( index );
			if( ote->IsPointers() ) {
				if( !IsNil( arg ) )
					return ArgumentFailure( index );
				addPointer( 0 );
				break;
			}
			if( !ote->IsNullTerminated() )
				return ArgumentFailure( index );
			Ote* narrow = ote;
			if( ote->m_oteClass == Pointers.ClassUtf16String ) {
				narrow = reinterpret_cast<Ote*>( AnsiString::New( reinterpret_cast<LPCWSTR>( ote->m_location ) ) );
				ReplaceArgument( slot, narrow );
			}
			addPointer( reinterpret_cast<uintptr_t>( narrow->m_location ) );
			break;
		}

		case ArgType::Ote:
			if( isInteger )
				return ArgumentFailure( index );
			// Fall through
		case ArgType::Oop:
			addPointer( arg );
			break;

		case ArgType::lppStruct:
		case static_cast<ArgType>( 44 ): // The old numbering
			index--;							// Skip the class literal index
												// Fall through
		case ArgType::lppVoid: {
			// SmallIntegers, nil, byte objects (their address, so the callee can write into them; for LargeIntegers
			// their value, of up to 64 bits), and pointer objects whose first instance variable is a byte object
			if( isInteger ) {
				addPointer( static_cast<uintptr_t>( intValue ) );
				break;
			}
			Ote* bytes = ote;
			if( ote->IsPointers() ) {
				if( IsNil( arg ) ) {
					addPointer( 0 );
					break;
				}
				bytes = StructureBytes( ote );
				if( bytes == nullptr )
					return ArgumentFailure( index );
			}
			if( bytes->m_oteClass == Pointers.ClassLargeInteger ) {
				uint64_t value;
				if( !IntPtrFromBytes( bytes, true, value ) )
					return ArgumentFailure( index );
				addPointer( static_cast<uintptr_t>( value ) );
			} else
				addPointer( reinterpret_cast<uintptr_t>( bytes->m_location ) );
			break;
		}

		case ArgType::Int64:
		case ArgType::UInt64: {
			// SmallIntegers (sign extended), nil, 4-byte objects (sign extended for #sqword, zero extended for #qword),
			// objects of up to 8 bytes, and for #qword 12-byte objects (LargeIntegers) whose top 4 bytes are zero
			const bool isSigned = static_cast<ArgType>( types[ index ] ) == ArgType::Int64;
			uint64_t value;
			if( isInteger )
				value = static_cast<uint64_t>( static_cast<int64_t>( intValue ) );
			else if( ote->IsPointers() ) {
				if( !IsNil( arg ) )
					return ArgumentFailure( index );
				value = 0;
			} else {
				const size_t size = ote->Size();
				const uint32_t* digits = reinterpret_cast<uint32_t*>( ote->m_location );
				if( size == sizeof( uint32_t ) )
					value = isSigned ? static_cast<uint64_t>( static_cast<int64_t>( static_cast<int32_t>( digits[ 0 ] ) ) ) : digits[ 0 ];
				else if( isSigned ? ( size > sizeof( uint32_t ) && size <= sizeof( uint64_t ) )
								  : ( size == sizeof( uint64_t ) || ( size == sizeof( uint64_t ) + sizeof( uint32_t ) && digits[ 2 ] == 0 ) ) )
					// N.B. Like ExternalCall.asm, a signed value is read as 8 bytes from objects of 5 to 7 bytes too
					value = static_cast<uint64_t>( digits[ 0 ] ) | ( static_cast<uint64_t>( digits[ 1 ] ) << 32 );
				else
					return ArgumentFailure( index );
			}
			addValue( FfiCall::Type::UInt64 ).u64 = value;
			break;
		}

		case ArgType::Guid:
		case ArgType::Variant: {
			// 16 bytes by value, from a byte object or an ExternalStructure's contents (not size checked)
			if( isInteger )
				return ArgumentFailure( index );
			Ote* bytes = StructureBytes( ote );
			if( bytes == nullptr )
				return ArgumentFailure( index );
			add( FfiCall::Type::Struct, BytesAddress( bytes ), 16 );
			break;
		}

		case ArgType::Struct:
		case ArgType::Struct32:
		case ArgType::Struct64:
		case static_cast<ArgType>( 40 ): // The old numbering
		case static_cast<ArgType>( 41 ):
		case static_cast<ArgType>( 42 ): {
			// A structure by value. The literal before the type is either the size (any byte object of that size, or an
			// ExternalStructure whose contents are) or the class (an instance of exactly that class)
			if( isInteger )
				return ArgumentFailure( index );
			const Oop literal = method->m_aLiterals[ types[ index - 1 ] ];
			const void* bytes;
			size_t size;
			if( IsIntegerObject( literal ) ) {
				size = static_cast<size_t>( IntegerValueOf( literal ) );
				Ote* contents = StructureBytes( ote );
				if( contents == nullptr )
					return ArgumentFailure( index );
				if( contents->m_oteClass->m_location->IsIndirect() )
					bytes = ExternalAddress::Value( contents );
				else {
					if( contents->Size() != size )
						return ArgumentFailure( index );
					bytes = contents->m_location;
				}
			} else {
				BehaviorOte* structClass = FromOop<BehaviorOte*>( literal );
				if( ote->m_oteClass != structClass )
					return ArgumentFailure( index );
				size = structClass->m_location->ExtraSpec();
				Ote* contents = StructureBytes( ote );
				if( contents == nullptr )
					return ArgumentFailure( index );
				bytes = BytesAddress( contents );
			}
			index--; // The class or size literal index
			add( FfiCall::Type::Struct, bytes, static_cast<uint32_t>( size ) );
			break;
		}

		default:
			// Void and the reserved types are not valid argument types
			return ArgumentFailure( index );
		}
	}

	// A structure result. x64 returns one of 1, 2, 4 or 8 bytes in RAX, and any other in memory: the caller passes a
	// pointer to a buffer as a hidden first argument, and the callee answers that pointer. A virtual function is a C++
	// member function, which returns every structure in memory, and the hidden argument comes after the object.
	const bool returnsStruct = returnType == ArgType::Struct || returnType == ArgType::Struct32 || returnType == ArgType::Struct64 || ( callDescriptor.returnType >= 40 && callDescriptor.returnType <= 42 );
	void* structBuffer = nullptr;
	if( returnsStruct ) {
		BehaviorOte* structClass = FromOop<BehaviorOte*>( method->m_aLiterals[ callDescriptor.returnParm ] );
		const size_t size = structClass->m_location->ExtraSpec();
		if( isVirtual || !( size == 1 || size == 2 || size == 4 || size == 8 ) ) {
			structBuffer = _alloca( size );
			first--;
			values[ first ].ptr = reinterpret_cast<uintptr_t>( structBuffer );
			const FfiCall::Arg hidden = { FfiCall::Type::Pointer, 0, &values[ first ] };
			if( isVirtual ) {
				args[ first ] = args[ first + 1 ];
				args[ first + 1 ] = hidden;
			} else
				args[ first ] = hidden;
		}
	}

	FfiCall::Type resultType;
	switch( returnType ) {
	case ArgType::Double:
	case ArgType::Date:
		resultType = FfiCall::Type::Double;
		break;
	case ArgType::Float:
		resultType = FfiCall::Type::Float;
		break;
	default:
		// All the others are returned in RAX, of which the conversion below reads as many bytes as the type has
		resultType = structBuffer != nullptr ? FfiCall::Type::Pointer : FfiCall::Type::UInt64;
		break;
	}

	StackFrame* const activeFrame = context->m_pActiveFrame;

	FfiCall::Result result;
	result.u64 = 0;
	if( !FfiCall::Call( proc, resultType, args + first, static_cast<unsigned>( maxArgs - first ), &result ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter );

	if( overlapped != nullptr )
		// Will not return if the overlapped call's thread is unwound
		overlapped->OnCallReturned();
	else if( context->m_pActiveFrame != activeFrame ) {
		// A callback unwound past this call (the process had an error): succeed, without touching the stack, so no
		// Smalltalk code runs after the primitive
		return context->m_stackPointer;
	}

	// Convert the result. The stack pointer is reloaded, as the call may have run callbacks.
	Oop* const resultSp = context->m_stackPointer - argCount;
	Oop answer;
	bool isNewObject = false; // A new object (not an existing or constant one), to be added to the ZCT
	const uint32_t value = result.u32;

	switch( callDescriptor.returnType ) {
	case static_cast<uint8_t>( ArgType::Oop ):
		answer = static_cast<Oop>( value );
		isNewObject = !IsIntegerObject( answer );
		break;

	case static_cast<uint8_t>( ArgType::Ote ):
		answer = static_cast<Oop>( value );
		isNewObject = true;
		break;

	case static_cast<uint8_t>( ArgType::lpVoid ):
		answer = ToOop( ExternalAddress::New( Pointers.ClassExternalAddress, reinterpret_cast<void*>( result.ptr ) ) );
		isNewObject = true;
		break;

	case static_cast<uint8_t>( ArgType::Char ):
		answer = ToOop( Character::NewAnsi( static_cast<unsigned char>( value ) ) );
		break;

	case static_cast<uint8_t>( ArgType::Char32 ):
	case static_cast<uint8_t>( ArgType::Char16 ): {
		CharOte* oteChar = callDescriptor.returnType == static_cast<uint8_t>( ArgType::Char32 )
							   ? Character::NewUtf32( static_cast<char32_t>( value ) )
							   : Character::NewUtf16( static_cast<char16_t>( value ) );
		answer = ToOop( oteChar );
		isNewObject = oteChar->m_count == 0;
		break;
	}

	case static_cast<uint8_t>( ArgType::UInt8 ):
		answer = IntegerObjectOf( value & 0xFF );
		break;

	case static_cast<uint8_t>( ArgType::Int8 ):
		answer = IntegerObjectOf( static_cast<int8_t>( value ) );
		break;

	case static_cast<uint8_t>( ArgType::UInt16 ):
		answer = IntegerObjectOf( value & 0xFFFF );
		break;

	case static_cast<uint8_t>( ArgType::Int16 ):
		answer = IntegerObjectOf( static_cast<int16_t>( value ) );
		break;

	case static_cast<uint8_t>( ArgType::HResult ):
	case static_cast<uint8_t>( ArgType::NTStatus ):
		if( static_cast<int32_t>( value ) < 0 )
			// A failure code: the primitive fails with it, packed as for the other primitive failure codes
			return Primitive::Failure( static_cast<_PrimitiveFailureCode>( PFC_FROM_HRESULT( value ) ) );
		answer = Integer::NewUnsigned32( value );
		isNewObject = !IsIntegerObject( answer );
		break;

	case static_cast<uint8_t>( ArgType::Errno ):
		if( value != 0 )
			// The primitive fails with the error number as the failure code (as a SmallInteger, wrapping like
			// ExternalCall.asm did for values that don't fit)
			return Primitive::Failure( static_cast<_PrimitiveFailureCode>( static_cast<uint32_t>( value ) * 2 + 1 ) );
		answer = IntegerObjectOf( 0 );
		break;

	case static_cast<uint8_t>( ArgType::UInt32 ):
		answer = Integer::NewUnsigned32( value );
		isNewObject = !IsIntegerObject( answer );
		break;

	case static_cast<uint8_t>( ArgType::Int32 ):
		answer = Integer::NewSigned32( static_cast<int32_t>( value ) );
		isNewObject = !IsIntegerObject( answer );
		break;

	case static_cast<uint8_t>( ArgType::UIntPtr ):
		answer = Integer::NewUnsigned64( result.ptr );
		isNewObject = !IsIntegerObject( answer );
		break;

	case static_cast<uint8_t>( ArgType::IntPtr ):
		answer = Integer::NewSigned64( static_cast<intptr_t>( result.ptr ) );
		isNewObject = !IsIntegerObject( answer );
		break;

	case static_cast<uint8_t>( ArgType::Bool ):
		answer = ToOop( value != 0 ? Pointers.True : Pointers.False );
		break;

	case static_cast<uint8_t>( ArgType::Bool8 ):
		answer = ToOop( ( value & 0xFF ) != 0 ? Pointers.True : Pointers.False );
		break;

	case static_cast<uint8_t>( ArgType::VarBool ):
		answer = ToOop( ( value & 0xFFFF ) != 0 ? Pointers.True : Pointers.False );
		break;

	case static_cast<uint8_t>( ArgType::Handle ):
		if( result.ptr == 0 )
			answer = ToOop( Pointers.Nil );
		else {
			answer = ToOop( ExternalHandle::New( reinterpret_cast<HANDLE>( result.ptr ) ) );
			isNewObject = true;
		}
		break;

	case static_cast<uint8_t>( ArgType::Float ):
		answer = ToOop( Float::New( static_cast<double>( result.f ) ) );
		isNewObject = true;
		break;

	case static_cast<uint8_t>( ArgType::Double ):
		answer = ToOop( Float::New( result.d ) );
		isNewObject = true;
		break;

	case static_cast<uint8_t>( ArgType::Date ):
		answer = ToOop( ExternalStructure::New( Pointers.ClassDATE, &result.d ) );
		isNewObject = true;
		break;

	case static_cast<uint8_t>( ArgType::Bstr ):
		answer = ToOop( ExternalAddress::New( Pointers.ClassBSTR, reinterpret_cast<void*>( result.ptr ) ) );
		isNewObject = true;
		break;

	case static_cast<uint8_t>( ArgType::lpwStr ):
		if( result.ptr == 0 )
			answer = ToOop( Pointers.Nil );
		else {
			answer = ToOop( Utf16String::New( reinterpret_cast<LPCWSTR>( result.ptr ) ) );
			isNewObject = true;
		}
		break;

	case static_cast<uint8_t>( ArgType::lpStr ):
		if( result.ptr == 0 )
			answer = ToOop( Pointers.Nil );
		else {
			answer = ToOop( AnsiString::New( reinterpret_cast<LPCSTR>( result.ptr ) ) );
			isNewObject = true;
		}
		break;

	case static_cast<uint8_t>( ArgType::lppVoid ):
		answer = ToOop( ExternalStructure::NewPointer( Pointers.ClassLPVOID, reinterpret_cast<void*>( result.ptr ) ) );
		isNewObject = true;
		break;

	case static_cast<uint8_t>( ArgType::UInt64 ):
		answer = Integer::NewUnsigned64( result.u64 );
		isNewObject = !IsIntegerObject( answer );
		break;

	case static_cast<uint8_t>( ArgType::Int64 ):
		answer = Integer::NewSigned64( static_cast<int64_t>( result.u64 ) );
		isNewObject = !IsIntegerObject( answer );
		break;

	case static_cast<uint8_t>( ArgType::Variant ):
		answer = ToOop( ExternalStructure::New( Pointers.ClassVARIANT, reinterpret_cast<void*>( result.ptr ) ) );
		isNewObject = true;
		break;

	case static_cast<uint8_t>( ArgType::Guid ):
		answer = ToOop( ObjectMemory::NewByteObject( Pointers.ClassGUID, sizeof( GUID ), reinterpret_cast<void*>( result.ptr ) ) );
		isNewObject = true;
		break;

	case static_cast<uint8_t>( ArgType::ComPtr ): // N.B. Should really AddRef this one
	case static_cast<uint8_t>( ArgType::lppStruct ):
	case static_cast<uint8_t>( ArgType::lpStruct ):
	case 43: // The old numbering
	case 44:
	case 45: {
		BehaviorOte* structClass = FromOop<BehaviorOte*>( method->m_aLiterals[ callDescriptor.returnParm ] );
		answer = ToOop( ExternalStructure::NewPointer( structClass, reinterpret_cast<void*>( result.ptr ) ) );
		isNewObject = true;
		break;
	}

	case static_cast<uint8_t>( ArgType::Struct ):
	case static_cast<uint8_t>( ArgType::Struct32 ):
	case static_cast<uint8_t>( ArgType::Struct64 ):
	case 40: // The old numbering
	case 41:
	case 42: {
		// A structure, in the buffer passed for it, or else in RAX
		BehaviorOte* structClass = FromOop<BehaviorOte*>( method->m_aLiterals[ callDescriptor.returnParm ] );
		answer = ToOop( ExternalStructure::New( structClass, structBuffer != nullptr ? structBuffer : &result.u64 ) );
		isNewObject = true;
		break;
	}

	default:
		// Void (and the reserved types): pop the arguments, leaving the receiver as the result
		return resultSp;
	}

	*resultSp = answer;
	if( isNewObject )
		ZeroCountTable::Add( FromOop<Ote*>( answer ) );
	return resultSp;
}

///////////////////////////////////////////////////////////////////////////////
// The primitives

// The method's descriptor, its first literal (a byte object)
static ExternalMethodDescriptor* MethodDescriptor( CompiledMethod* method )
{
	return reinterpret_cast<ExternalMethodDescriptor*>( FromOop<BytesOte*>( method->m_aLiterals[ LibCallArgArray ] )->m_location );
}

// Call a function in a DLL; the receiver is the ExternalLibrary
Oop* ExternalCalls::DllCall( Oop* const sp, primargcount_t argCount )
{
	Registers& registers = Interpreter::GetRegisters();
	CompiledMethod* method = registers.m_oopNewMethod->m_location;
	ExternalMethodDescriptor* descriptor = MethodDescriptor( method );
	FARPROC proc = ProcAddressCache::Lookup( descriptor );
	if( proc == nullptr ) {
		proc = ProcAddress( descriptor, FromOop<LibraryOte*>( *( sp - argCount ) ) );
		if( proc == nullptr )
			return Primitive::Failure( _PrimitiveFailureCode::ProcNotFound );
	}
	return Call( proc, argCount, descriptor, method, &registers, nullptr, false );
}

// Call a virtual function of a C++ or COM object. The receiver is a byte object holding the object (its first 8 bytes
// point to the virtual function table), or an indirection to it, or a pointer object (an ExternalStructure) whose first
// instance variable is such a byte object. The descriptor's proc field is 4 times the function's index in the table.
Oop* ExternalCalls::VirtualCall( Oop* const sp, primargcount_t argCount )
{
	Registers& registers = Interpreter::GetRegisters();
	CompiledMethod* method = registers.m_oopNewMethod->m_location;
	ExternalMethodDescriptor* descriptor = MethodDescriptor( method );

	Oop receiver = *( sp - argCount );
	if( IsIntegerObject( receiver ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidPointer );
	Ote* oteThis = StructureBytes( FromOop<Ote*>( receiver ) );
	if( oteThis == nullptr )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidPointer );

	uint8_t* object = static_cast<uint8_t*>( BytesAddress( oteThis ) );
	uint8_t* vtable = *reinterpret_cast<uint8_t**>( object );
	// The descriptor holds 4 times the function's index in the table
	FARPROC proc = reinterpret_cast<FARPROC*>( vtable )[ descriptor->proc / sizeof( uint32_t ) ];
	return Call( proc, argCount, descriptor, method, &registers, nullptr, true );
}

FARPROC ExternalCalls::ProcAddress( ExtCall::ExternalMethodDescriptor* descriptor, LibraryOte* oteReceiver )
{
	HMODULE hModule = static_cast<HMODULE>( ExternalHandle::Value( oteReceiver->m_location->m_handle.get() ) );
	LPCSTR procName = reinterpret_cast<LPCSTR>( descriptor->descriptor.args + descriptor->descriptor.argsLen );
	int ordinal = atoi( procName );
	if( ordinal != 0 )
		procName = MAKEINTRESOURCEA( ordinal );

	FARPROC proc = ::GetProcAddress( hModule, procName );
	if( proc != nullptr )
		ProcAddressCache::Add( descriptor, proc );

	return proc;
}

Oop* ExternalCalls::CallOverlapped( CompiledMethod* method, argcount_t argCount, OverlappedCall* overlapped, Registers* context )
{
	ExternalMethodDescriptor* descriptor = MethodDescriptor( method );
	FARPROC proc = ProcAddressCache::Lookup( descriptor );
	if( proc == nullptr ) {
		proc = ProcAddress( descriptor, FromOop<LibraryOte*>( *( context->m_stackPointer - argCount ) ) );
		if( proc == nullptr )
			return Primitive::Failure( _PrimitiveFailureCode::ProcNotFound );
	}
	return Call( proc, argCount, descriptor, method, context, overlapped, false );
}

Oop* ExternalCalls::OverlappedDllCall( Oop* const, primargcount_t argCount )
{
	CompiledMethod* method = Interpreter::m_registers.m_oopNewMethod->m_location;

#ifdef _DEBUG
	{
		tracelock lock( Trace() );
		Trace() << L"primAsync32: Prepare to call " << *method << L" from " << Interpreter::ActualActiveProcessPointer() << std::endl;
	}
#endif

	OverlappedCallPtr pCall = OverlappedCall::GetActiveProcessOverlappedCall();
	if( pCall ) {
		_PrimitiveFailureCode retCode = pCall->Initiate( method, argCount );
		if( retCode == _PrimitiveFailureCode::NoError ) {

			assert( ProcessScheduler::IsNewProcessWaiting() );

			// The overlapped call may already have returned, in which case a process switch
			// will not occur, so we must notify the overlapped call that it can complete as
			// it will not receive a notification from either finishing the handling of an interrupt
			// or by switching back to the process
			if( !Interpreter::CheckProcessSwitch() )
				pCall->OnActivateProcess();

#ifdef _DEBUG
			{
				tracelock lock( Trace() );
				Trace() << L"registers.sp = " << Interpreter::m_registers.m_stackPointer << L" frame.sp = " << Interpreter::m_registers.m_pActiveProcess->SlotAt( Interpreter::m_registers.m_pActiveFrame->m_sp ) << std::endl;
			}
#endif

			return Interpreter::m_registers.m_stackPointer;
		}

		return Primitive::Failure( retCode );
	} else
		return Primitive::Failure( _PrimitiveFailureCode::NoMemory );
}
