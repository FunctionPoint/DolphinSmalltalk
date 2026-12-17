"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2ObjectCollectionView
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ObjectCollectionView guid: ( IID fromString: '{0f36fd87-4f69-4415-98da-888f89fb9a33}' )!

ICoreWebView2ObjectCollectionView comment: '`ICoreWebView2ObjectCollectionView` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ObjectCollectionView'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(0f36fd87-4f69-4415-98da-888f89fb9a33)
]
interface ICoreWebView2ObjectCollectionView : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall Count(
		[out, retval]unsigned int* value);
	[id(0x60010001)]
	HRESULT __stdcall GetValueAtIndex(
		[in]unsigned int index,
		[out, retval]IUnknown** value);
};
```
'!

!ICoreWebView2ObjectCollectionView categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ObjectCollectionView methodsFor!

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
			[out, retval]IUnknown** value);"

	<virtual stdcall: hresult 5 dword IUnknown**>
	^self invalidCall: _failureCode! !

!ICoreWebView2ObjectCollectionView categoriesForMethods!
get_Count:!**auto generated**!COM Interfaces-ICoreWebView2ObjectCollectionView!private! !
GetValueAtIndex:value:!**auto generated**!COM Interfaces-ICoreWebView2ObjectCollectionView!private! !
!

!ICoreWebView2ObjectCollectionView class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ObjectCollectionView'
		ICoreWebView2ObjectCollectionView defineTemplate"

	self
		defineFunction: #get_Count:
			argumentTypes: 'dword*';
		defineFunction: #GetValueAtIndex:value:
			argumentTypes: 'dword IUnknown**'
! !

!ICoreWebView2ObjectCollectionView class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

