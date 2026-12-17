#pragma once

// ImageExports.h: the data Dolphin.exe exports to the image (defined in ImageExports.cpp, listed in Vm.def). The image
// looks these up by name, at fixed addresses, so they are plain variables, which the parts of the VM that own the
// values fill in when they are initialised.

struct VtableThunk;

extern "C" {
// The ANSI code page of AnsiStrings, and the character that replaces invalid UTF input (CharacterMaps::Initialize)
extern unsigned int AnsiCodePage;
extern wchar_t UnicodeDefaultChar;

// The shared vtable of all Smalltalk COM objects: pointers to the thunks that CallIn::InitializeVtable builds.
// Exported as VTable (Vm.def), the name the image looks up
constexpr size_t VtableSize = 1024;
extern VtableThunk* Vtable[ VtableSize ];
}
