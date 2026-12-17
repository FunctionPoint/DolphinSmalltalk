"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2ServiceWorkerRegistrationCollectionView
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ServiceWorkerRegistrationCollectionView guid: ( IID fromString: '{83d8cfa9-ef83-5447-9431-91c203c4c9d8}' )!

ICoreWebView2ServiceWorkerRegistrationCollectionView comment: '`ICoreWebView2ServiceWorkerRegistrationCollectionView` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ServiceWorkerRegistrationCollectionView'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(83d8cfa9-ef83-5447-9431-91c203c4c9d8)
]
interface ICoreWebView2ServiceWorkerRegistrationCollectionView : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall Count(
		[out, retval]unsigned int* value);
	[id(0x60010001)]
	HRESULT __stdcall GetValueAtIndex(
		[in]unsigned int index,
		[out, retval]ICoreWebView2ServiceWorkerRegistration** value);
};
```
'!

!ICoreWebView2ServiceWorkerRegistrationCollectionView categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ServiceWorkerRegistrationCollectionView methodsFor!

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
			[out, retval]ICoreWebView2ServiceWorkerRegistration** value);"

	<virtual stdcall: hresult 5 dword ICoreWebView2ServiceWorkerRegistration**>
	^self invalidCall: _failureCode! !

!ICoreWebView2ServiceWorkerRegistrationCollectionView categoriesForMethods!
get_Count:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerRegistrationCollectionView!private! !
GetValueAtIndex:value:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerRegistrationCollectionView!private! !
!

!ICoreWebView2ServiceWorkerRegistrationCollectionView class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ServiceWorkerRegistrationCollectionView'
		ICoreWebView2ServiceWorkerRegistrationCollectionView defineTemplate"

	self
		defineFunction: #get_Count:
			argumentTypes: 'dword*';
		defineFunction: #GetValueAtIndex:value:
			argumentTypes: 'dword ICoreWebView2ServiceWorkerRegistration**'
! !

!ICoreWebView2ServiceWorkerRegistrationCollectionView class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

