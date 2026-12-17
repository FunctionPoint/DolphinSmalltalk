WinSock2.idl is a modified version of WinSock2.h, written as an interface definition. Compiled into a type library, it can be used with the Active-X Component Wizard to auto-generate the external functions, constants and structures for WinSock2 in Dolphin.

To build the type library, run MIDL from a Visual Studio Developer Command Prompt in this folder:

    midl /win32 WinSock2.idl /tlb WinSock2.tlb

MIDL also writes WinSock2.h and WinSock2_i.c, which aren't needed and can be deleted.

(The Visual Studio project that used to do this, WinSock2.sln/.vcproj, was removed.)

Original note by Blair
