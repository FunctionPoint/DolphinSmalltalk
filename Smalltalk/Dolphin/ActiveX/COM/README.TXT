Dolphin COM Support
-------------------

The package OLE COM.pax in this folder provides Dolphin's basic COM support, and is installed in the standard image. It covers calling and implementing COM interfaces, class factories, automatic reference counting, aggregation, Dolphin as an out-of-process server, and the interfaces IUnknown, IMalloc, IClassFactory, IClassFactory2, IErrorInfo, IServiceProvider and the IEnumXXXX enumerators.

The other ActiveX packages build on it, each in its own folder under Smalltalk\Dolphin\ActiveX: Automation, Connection Points, Structured Storage (OLE compound files: IStorage, IStream, ILockBytes, ...), Persist (persistence and data transfer), Property Bags, Property Sets, Drag&Drop, Categories, OCX (ActiveX control hosting), Shell, Components and Deprecated.

Dolphin can't be registered as an in-process server, since that needs a deployment stub, which this version doesn't have.

Samples
-------

These are in Smalltalk\Samples\ActiveX and can be installed with the package browser. Their package comments give further instructions.

1) Random\COM Random Stream.pax

A random number generator implemented as a COM server (COMRandomStream) and used through its interface (IRandomStream). Its interface is automation compatible, so once its type library, Random.tlb, is registered, other processes (for example the Visual Basic client in the same folder) can use it without a marshalling DLL, starting Dolphin as an out-of-process server.

2) EnumRECT\EnumRect.pax

A Smalltalk version of the EnumRECT sample in Kraig Brockschmidt's book "Inside OLE", which shows how the book's C++ classes map onto Dolphin's COM framework.

3) Inside COM\Inside COM Ch8 Ex2.pax

The aggregation example from chapter 8 of Dale Rogerson's book "Inside COM", which relates aggregation in Dolphin's COM framework to the book's C++ implementation.

4) Web Browser\Simple Web Browser.pax

A minimal web browser built on the WebView2 (Microsoft Edge) control.
