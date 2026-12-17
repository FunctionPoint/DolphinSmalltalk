"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2BrowserExtensionList
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2BrowserExtensionList guid: ( IID fromString: '{2ef3d2dc-bd5f-4f4d-90af-fd67798f0c2f}' )!

ICoreWebView2BrowserExtensionList comment: '`ICoreWebView2BrowserExtensionList` is a wrapper class for the COM interface ''WebView2.ICoreWebView2BrowserExtensionList'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(2ef3d2dc-bd5f-4f4d-90af-fd67798f0c2f)
]
interface ICoreWebView2BrowserExtensionList : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall Count(
		[out, retval]unsigned int* value);
	[id(0x60010001)]
	HRESULT __stdcall GetValueAtIndex(
		[in]unsigned int index,
		[out, retval]ICoreWebView2BrowserExtension** value);
};
```
'!

!ICoreWebView2BrowserExtensionList categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2BrowserExtensionList methodsFor!

get_Count: value
	"Private - Get the value of the 'Count' property of the receiver.

		HRESULT __stdcall Count(
			[out, retval]unsigned int* value);"

	<virtual stdcall: hresult 4 dword*>
	^self invalidCall: _failureCode!

GetValueAtIndex: index value: value
	"Private - Invoke the GetValueAtIndex() method of the COM object.

		HRESULT __stdcall GetValueAtIndex(
			[in]unsigned int index,
			[out, retval]ICoreWebView2BrowserExtension** value);"

	<virtual stdcall: hresult 5 dword ICoreWebView2BrowserExtension**>
	^self invalidCall: _failureCode! !

!ICoreWebView2BrowserExtensionList categoriesForMethods!
get_Count:!**auto generated**!COM Interfaces-ICoreWebView2BrowserExtensionList!private! !
GetValueAtIndex:value:!**auto generated**!COM Interfaces-ICoreWebView2BrowserExtensionList!private! !
!

!ICoreWebView2BrowserExtensionList class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2BrowserExtensionList'
		ICoreWebView2BrowserExtensionList defineTemplate"

	self
		defineFunction: #get_Count:
			argumentTypes: 'dword*';
		defineFunction: #GetValueAtIndex:value:
			argumentTypes: 'dword ICoreWebView2BrowserExtension**'
! !

!ICoreWebView2BrowserExtensionList class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

