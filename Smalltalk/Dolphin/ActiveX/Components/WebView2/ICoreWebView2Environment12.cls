"Filed out from Dolphin Smalltalk"!

ICoreWebView2Environment11 subclass: #ICoreWebView2Environment12
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2Environment12 guid: ( IID fromString: '{f503db9b-739f-48dd-b151-fdfcf253f54e}' )!

ICoreWebView2Environment12 comment: '`ICoreWebView2Environment12` is a wrapper class for the COM interface ''WebView2.ICoreWebView2Environment12'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(f503db9b-739f-48dd-b151-fdfcf253f54e)
]
interface ICoreWebView2Environment12 : ICoreWebView2Environment11
 {
	[id(0x600c0000)]
	HRESULT __stdcall CreateSharedBuffer(
		[in]unsigned __int64 Size,
		[out, retval]ICoreWebView2SharedBuffer** value);
};
```
'!

!ICoreWebView2Environment12 categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2Environment12 methodsFor!

CreateSharedBuffer: size value: value
	"Private - Invoke the CreateSharedBuffer() method of the COM object.

		HRESULT __stdcall CreateSharedBuffer(
			[in]unsigned __int64 Size,
			[out, retval]ICoreWebView2SharedBuffer** value);"

	<virtual stdcall: hresult 25 qword ICoreWebView2SharedBuffer**>
	^self invalidCall: _failureCode! !

!ICoreWebView2Environment12 categoriesForMethods!
CreateSharedBuffer:value:!**auto generated**!COM Interfaces-ICoreWebView2Environment12!private! !
!

!ICoreWebView2Environment12 class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2Environment12'
		ICoreWebView2Environment12 defineTemplate"

	self
		defineFunction: #CreateSharedBuffer:value:
			argumentTypes: 'qword ICoreWebView2SharedBuffer**'
! !

!ICoreWebView2Environment12 class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

