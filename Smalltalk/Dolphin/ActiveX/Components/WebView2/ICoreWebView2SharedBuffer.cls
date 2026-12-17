"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2SharedBuffer
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2SharedBuffer guid: ( IID fromString: '{b747a495-0c6f-449e-97b8-2f81e9d6ab43}' )!

ICoreWebView2SharedBuffer comment: '`ICoreWebView2SharedBuffer` is a wrapper class for the COM interface ''WebView2.ICoreWebView2SharedBuffer'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(b747a495-0c6f-449e-97b8-2f81e9d6ab43)
]
interface ICoreWebView2SharedBuffer : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall Size(
		[out, retval]unsigned __int64* value);
	[id(0x60010001), propget]
	HRESULT __stdcall Buffer(
		[out, retval]BYTE** value);
	[id(0x60010002)]
	HRESULT __stdcall OpenStream(
		[out, retval]IStream** value);
	[id(0x60010003), propget]
	HRESULT __stdcall FileMappingHandle(
		[out, retval]void** value);
	[id(0x60010004)]
	HRESULT __stdcall Close();
};
```
'!

!ICoreWebView2SharedBuffer categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2SharedBuffer methodsFor!

Close
	"Private - Invoke the Close() method of the COM object.

		HRESULT __stdcall Close();"

	<virtual stdcall: hresult 8>
	^self invalidCall: _failureCode!

get_Buffer: value
	"Private - Get the value of the 'Buffer' property of the receiver.

		HRESULT __stdcall Buffer(
			[out, retval]BYTE** value);"

	<virtual stdcall: hresult 5 byte**>
	^self invalidCall: _failureCode!

get_FileMappingHandle: value
	"Private - Get the value of the 'FileMappingHandle' property of the receiver.

		HRESULT __stdcall FileMappingHandle(
			[out, retval]void** value);"

	<virtual stdcall: hresult 7 void**>
	^self invalidCall: _failureCode!

get_Size: value
	"Private - Get the value of the 'Size' property of the receiver.

		HRESULT __stdcall Size(
			[out, retval]unsigned __int64* value);"

	<virtual stdcall: hresult 4 qword*>
	^self invalidCall: _failureCode!

OpenStream: value
	"Private - Invoke the OpenStream() method of the COM object.

		HRESULT __stdcall OpenStream(
			[out, retval]IStream** value);"

	<virtual stdcall: hresult 6 IStream**>
	^self invalidCall: _failureCode! !

!ICoreWebView2SharedBuffer categoriesForMethods!
Close!**auto generated**!COM Interfaces-ICoreWebView2SharedBuffer!private! !
get_Buffer:!**auto generated**!COM Interfaces-ICoreWebView2SharedBuffer!private! !
get_FileMappingHandle:!**auto generated**!COM Interfaces-ICoreWebView2SharedBuffer!private! !
get_Size:!**auto generated**!COM Interfaces-ICoreWebView2SharedBuffer!private! !
OpenStream:!**auto generated**!COM Interfaces-ICoreWebView2SharedBuffer!private! !
!

!ICoreWebView2SharedBuffer class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2SharedBuffer'
		ICoreWebView2SharedBuffer defineTemplate"

	self
		defineFunction: #get_Size:
			argumentTypes: 'qword*';
		defineFunction: #get_Buffer:
			argumentTypes: 'byte**';
		defineFunction: #OpenStream:
			argumentTypes: 'IStream**';
		defineFunction: #get_FileMappingHandle:
			argumentTypes: 'void**';
		defineFunction: #Close
! !

!ICoreWebView2SharedBuffer class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

