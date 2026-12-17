"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2File
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2File guid: ( IID fromString: '{f2c19559-6bc1-4583-a757-90021be9afec}' )!

ICoreWebView2File comment: '`ICoreWebView2File` is a wrapper class for the COM interface ''WebView2.ICoreWebView2File'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(f2c19559-6bc1-4583-a757-90021be9afec)
]
interface ICoreWebView2File : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall Path(
		[out, retval]LPWSTR* value);
};
```
'!

!ICoreWebView2File categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2File methodsFor!

get_Path: value
	"Private - Get the value of the 'Path' property of the receiver.

		HRESULT __stdcall Path(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 4 lpwstr*>
	^self invalidCall: _failureCode! !

!ICoreWebView2File categoriesForMethods!
get_Path:!**auto generated**!COM Interfaces-ICoreWebView2File!private! !
!

!ICoreWebView2File class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2File'
		ICoreWebView2File defineTemplate"

	self
		defineFunction: #get_Path:
			argumentTypes: 'lpwstr*'
! !

!ICoreWebView2File class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

