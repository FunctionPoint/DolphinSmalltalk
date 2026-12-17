/* fficonfig.h for building libffi with MSVC (cl and ml) for x64 Windows, as a static library.

   libffi's configure script generates this file, but it doesn't run with MSVC, so this is written by hand with
   only what the x86 sources use (prep_cif.c, types.c, raw_api.c, java_raw_api.c, closures.c, tramp.c, x86/ffiw64.c
   and x86/win64_intel.S). Used by BuildLibffi.ps1; not needed by code that only includes ffi.h. */

#define HAVE_MEMCPY 1
#define HAVE_STDINT_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_STRING_H 1
#define STDC_HEADERS 1

#define SIZEOF_DOUBLE 8
#define SIZEOF_LONG_DOUBLE 8
#define SIZEOF_SIZE_T 8

#define PACKAGE "libffi"
#define PACKAGE_NAME "libffi"

/* No symbol visibility on Windows */
#ifdef LIBFFI_ASM
#define FFI_HIDDEN( name )
#else
#define FFI_HIDDEN
#endif
