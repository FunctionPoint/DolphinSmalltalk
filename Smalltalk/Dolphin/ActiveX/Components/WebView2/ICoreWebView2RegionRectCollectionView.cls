"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2RegionRectCollectionView
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2RegionRectCollectionView guid: ( IID fromString: '{333353b8-48bf-4449-8fcc-22697faf5753}' )!

ICoreWebView2RegionRectCollectionView comment: '`ICoreWebView2RegionRectCollectionView` is a wrapper class for the COM interface ''WebView2.ICoreWebView2RegionRectCollectionView'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(333353b8-48bf-4449-8fcc-22697faf5753)
]
interface ICoreWebView2RegionRectCollectionView : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall Count(
		[out, retval]unsigned int* value);
	[id(0x60010001)]
	HRESULT __stdcall GetValueAtIndex(
		[in]unsigned int index,
		[out, retval]RECT* value);
};
```
'!

!ICoreWebView2RegionRectCollectionView categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2RegionRectCollectionView methodsFor!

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
			[out, retval]RECT* value);"

	<virtual stdcall: hresult 5 dword RECT*>
	^self invalidCall: _failureCode! !

!ICoreWebView2RegionRectCollectionView categoriesForMethods!
get_Count:!**auto generated**!COM Interfaces-ICoreWebView2RegionRectCollectionView!private! !
GetValueAtIndex:value:!**auto generated**!COM Interfaces-ICoreWebView2RegionRectCollectionView!private! !
!

!ICoreWebView2RegionRectCollectionView class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2RegionRectCollectionView'
		ICoreWebView2RegionRectCollectionView defineTemplate"

	self
		defineFunction: #get_Count:
			argumentTypes: 'dword*';
		defineFunction: #GetValueAtIndex:value:
			argumentTypes: 'dword RECT*'
! !

!ICoreWebView2RegionRectCollectionView class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

