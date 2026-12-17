#pragma once

// ExternalCallFormat.h: the format of compiled external call methods, which the compiler writes and the external call
// primitives read: the primitive numbers, calling conventions and argument types, and the call descriptor that is the
// method's first literal.

namespace ExtCall {
// Enums used for external call primitives

// Location of data in the literal frame (first literal)
static constexpr size_t LibCallArgArray = 0;

// External call primitives
enum class PrimitiveIndex : uint8_t {
	Callback = 0,
	VirtualCall = 80,
	AsyncLibCall = 48,
	LibCall = 96
};

// Calling conventions (fastcall not supported)
enum class DeclSpec : uint8_t {
	StdCall,
	CDecl,
	ThisCall,
	FastCall,
	NumCallConventions
};

// Argument types
// Note that differentiation between signed and unsigned types is only
// really relevant to return values if using SmallIntegers
// VOID is only supported as a return type
enum class ArgType : uint8_t {
	Void = 0,
	lpVoid,	  // 1
	Char,	  // 2		char, ANSI char
	UInt8,	  // 3
	Int8,	  // 4
	UInt16,	  // 5
	Int16,	  // 6
	UInt32,	  // 7
	Int32,	  // 8
	Bool,	  // 9
	Handle,	  // 10
	Double,	  // 11
	lpStr,	  // 12
	Oop,	  // 13
	Float,	  // 14
	lppVoid,  // 15
	HResult,  // 16
	lpwStr,	  // 17	OLECHAR*, Utf16 string
	UInt64,	  // 18	Unsigned 64-bit LARGE_INTEGER
	Int64,	  // 19	Signed 64-bit LARGE_INTEGER
	Ote,	  // 20	Same as Oop, but disallows immediate objects
	Bstr,	  // 21	VB String
	Variant,  // 22	VB Variant type
	Date,	  // 23	VB Date type
	VarBool,  // 24	VB Boolean type
	Guid,	  // 25	GUID (128-bit unique number)
	UIntPtr,  // 26
	IntPtr,	  // 27
	NTStatus, // 28
	Errno,	  // 29	integer return code, fails external call if non-zero
	Bool8,	  // 30	8-bit boolean return code (0 false, non-zero true)
	Char32,	  // 31	char32_t, UTF-32 code point
	Char16,	  // 32	char16_t, UTF-16 code unit
	          // 33	Reserved for char8_t, UTF-8 code unit
	          // 34	Reserved for UTF-8 string
	Struct = 50, // 50
	Struct32,	 // 51
	Struct64,	 // 52
	lpStruct,	 // 53
	lppStruct,	 // 54
	ComPtr,		 // 55
	Max = 63
};

#pragma pack( push, 1 )

// Disable warning about zero sized struct members
#pragma warning( disable : 4200 )

struct CallDescriptor {
	uint8_t callConv;
	uint8_t argsLen;
	uint8_t returnParm;
	uint8_t returnType;
	uint8_t args[];
};

// proc is 4 bytes, as in the image. For a call to a DLL function it is 0
// until the function is looked up, then the function's number in the VM's
// table of looked-up functions plus 1 (ProcAddressCache). For a virtual call
// it is 4 times the function's index in the virtual function table.
struct ExternalMethodDescriptor {
	uint32_t proc;
	CallDescriptor descriptor;
};

#pragma pack( pop )
} // namespace ExtCall