"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2SharedWorkerCollectionView
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2SharedWorkerCollectionView guid: ( IID fromString: '{f8842b09-0108-5575-a965-3d76fd267050}' )!

ICoreWebView2SharedWorkerCollectionView comment: '`ICoreWebView2SharedWorkerCollectionView` is a wrapper class for the COM interface ''WebView2.ICoreWebView2SharedWorkerCollectionView'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(f8842b09-0108-5575-a965-3d76fd267050)
]
interface ICoreWebView2SharedWorkerCollectionView : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall Count(
		[out, retval]unsigned int* value);
	[id(0x60010001)]
	HRESULT __stdcall GetValueAtIndex(
		[in]unsigned int index,
		[out, retval]ICoreWebView2SharedWorker** value);
};
```
'!

!ICoreWebView2SharedWorkerCollectionView categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2SharedWorkerCollectionView methodsFor!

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
			[out, retval]ICoreWebView2SharedWorker** value);"

	<virtual stdcall: hresult 5 dword ICoreWebView2SharedWorker**>
	^self invalidCall: _failureCode! !

!ICoreWebView2SharedWorkerCollectionView categoriesForMethods!
get_Count:!**auto generated**!COM Interfaces-ICoreWebView2SharedWorkerCollectionView!private! !
GetValueAtIndex:value:!**auto generated**!COM Interfaces-ICoreWebView2SharedWorkerCollectionView!private! !
!

!ICoreWebView2SharedWorkerCollectionView class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2SharedWorkerCollectionView'
		ICoreWebView2SharedWorkerCollectionView defineTemplate"

	self
		defineFunction: #get_Count:
			argumentTypes: 'dword*';
		defineFunction: #GetValueAtIndex:value:
			argumentTypes: 'dword ICoreWebView2SharedWorker**'
! !

!ICoreWebView2SharedWorkerCollectionView class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

