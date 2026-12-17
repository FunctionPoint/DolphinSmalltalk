/******************************************************************************

	File: FfiCall.cpp

	Description:

	The VM's only use of libffi (see FfiCall.h). This file is compiled without
	the precompiled header (see its entry in Dolphin.vcxproj), as it includes
	none of the VM's other headers. libffi is linked statically
	(FFI_STATIC_BUILD).

	No heap memory is used: an external call can be abandoned by a Win32
	exception (a fault in the called function, or a callback that unwinds),
	which skips C++ destructors, so everything is on the stack (_alloca).

******************************************************************************/

#include "CompilerVersion.h"

#include "FfiCall.h"

#define FFI_STATIC_BUILD
#include <ffi.h>
#include <malloc.h>

namespace {

ffi_type* FfiTypeOf( FfiCall::Type type )
{
	switch( type ) {
	case FfiCall::Type::Void:
		return &ffi_type_void;
	case FfiCall::Type::UInt32:
		return &ffi_type_uint32;
	case FfiCall::Type::Pointer:
		return &ffi_type_pointer;
	case FfiCall::Type::UInt64:
		return &ffi_type_uint64;
	case FfiCall::Type::Float:
		return &ffi_type_float;
	case FfiCall::Type::Double:
		return &ffi_type_double;
	default:
		return nullptr;
	}
}

} // namespace

bool FfiCall::Call( void* function, Type resultType, const Arg* args, unsigned argCount, Result* result )
{
	ffi_type* resultFfiType = FfiTypeOf( resultType );
	if( resultFfiType == nullptr )
		return false;

	ffi_type** argTypes = static_cast<ffi_type**>( _alloca( ( argCount + 1 ) * sizeof( ffi_type* ) ) );
	void** argValues = static_cast<void**>( _alloca( ( argCount + 1 ) * sizeof( void* ) ) );
	for( unsigned i = 0; i < argCount; i++ ) {
		const Arg& arg = args[ i ];
		if( arg.type == Type::Struct ) {
			// libffi describes a structure by its members; a structure of arg.size bytes (byte members, so no
			// padding) has the right size, which is all the x64 convention looks at: one of 1, 2, 4 or 8 bytes is
			// passed in a register or stack slot, any other by reference to a copy
			if( arg.size == 0 )
				return false;
			ffi_type* structType = static_cast<ffi_type*>( _alloca( sizeof( ffi_type ) ) );
			ffi_type** members = static_cast<ffi_type**>( _alloca( ( arg.size + 1 ) * sizeof( ffi_type* ) ) );
			for( uint32_t j = 0; j < arg.size; j++ )
				members[ j ] = &ffi_type_uint8;
			members[ arg.size ] = nullptr;
			structType->size = 0;
			structType->alignment = 0;
			structType->type = FFI_TYPE_STRUCT;
			structType->elements = members;
			argTypes[ i ] = structType;
		} else {
			argTypes[ i ] = FfiTypeOf( arg.type );
			if( argTypes[ i ] == nullptr || argTypes[ i ] == &ffi_type_void )
				return false;
		}
		argValues[ i ] = const_cast<void*>( arg.value );
	}

	ffi_cif cif;
	// x64 Windows has one calling convention. (FFI_DEFAULT_ABI is the same, but
	// the convention is named: libffi also accepts FFI_GNUW64, ABI number 2.)
	if( ffi_prep_cif( &cif, FFI_WIN64, argCount, resultFfiType, argTypes ) != FFI_OK )
		return false;

	// libffi writes at least a whole ffi_arg for small integer results; Result is 8 bytes, so that is safe
	static_assert( sizeof( Result ) >= sizeof( ffi_arg ), "Result too small for libffi" );
	ffi_call( &cif, reinterpret_cast<void ( * )( void )>( function ), result, argValues );
	return true;
}
