# libffi

[libffi](https://github.com/libffi/libffi) calls functions whose signature is only known at run time. The VM uses it for the external call primitives (calls to DLL functions and to virtual functions of COM and C++ objects): `ExternalCalls\ExternalCalls.cpp` converts the Smalltalk arguments and results, and `ExternalCalls\FfiCall.cpp` makes the call through libffi.

| | |
|---|---|
| Version | 3.8.2 |
| Source | `libffi-3.8.2.tar.gz` from https://github.com/libffi/libffi/releases/tag/v3.8.2 (SHA-256 `a699fda2b090c4b46cb79cf60c4dacfce480eb05742c0de66acf3af174a47f92`) |
| Licence | MIT, see `LICENSE` |
| Built as | A static library for x64 Windows, linked into `Dolphin.exe` |

## Files

| File | Contents |
|---|---|
| `include\ffi.h`, `include\ffitarget.h` | The headers. `ffi.h` is generated from the source's `include\ffi.h.in`, for the target `X86_WIN64`. |
| `lib\ffi.lib` | The static library, built with `/MD /Zl`, so it links into both the Release (`/MD`) and Debug (`/MDd`) builds. |
| `fficonfig.h` | The build configuration, written by hand, as libffi's `configure` doesn't run with MSVC. Only needed to build the library. |
| `BuildLibffi.ps1` | Builds the library and headers from a libffi source release, with the Build Tools' compiler. |
| `LICENSE` | libffi's licence. |

## Rebuilding

Unpack a libffi source release and run, from PowerShell:

    src\ThirdParty\libffi\BuildLibffi.ps1 <folder of the unpacked source, e.g. ...\libffi-3.8.2>

The script finds the Build Tools for Visual Studio 2026 with `vswhere`, compiles the x64 sources (`prep_cif.c`, `types.c`, `raw_api.c`, `java_raw_api.c`, `closures.c`, `tramp.c`, `x86\ffiw64.c`, and `x86\win64_intel.S`, preprocessed with `cl /EP` and assembled with `ml64`), and replaces `include\`, `lib\ffi.lib` and `LICENSE` here.

The VM includes `ffi.h` in one file only, `ExternalCalls\FfiCall.cpp`, which is compiled without the precompiled header. On x64 there is one calling convention, `FFI_WIN64`, which every call uses.
