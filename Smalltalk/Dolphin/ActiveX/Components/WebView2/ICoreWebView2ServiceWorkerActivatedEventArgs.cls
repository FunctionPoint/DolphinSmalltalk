"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventArgs subclass: #ICoreWebView2ServiceWorkerActivatedEventArgs
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ServiceWorkerActivatedEventArgs guid: ( IID fromString: '{5685c4b6-a514-58b2-9721-b61ef4ccd9d8}' )!

ICoreWebView2ServiceWorkerActivatedEventArgs comment: '`ICoreWebView2ServiceWorkerActivatedEventArgs` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ServiceWorkerActivatedEventArgs'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(5685c4b6-a514-58b2-9721-b61ef4ccd9d8)
]
interface ICoreWebView2ServiceWorkerActivatedEventArgs : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall ActiveServiceWorker(
		[out, retval]ICoreWebView2ServiceWorker** value);
};
```
'!

!ICoreWebView2ServiceWorkerActivatedEventArgs categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ServiceWorkerActivatedEventArgs methodsFor!

get_ActiveServiceWorker: value
	"Private - Get the value of the 'ActiveServiceWorker' property of the receiver.

		HRESULT __stdcall ActiveServiceWorker(
			[out, retval]ICoreWebView2ServiceWorker** value);"

	<virtual stdcall: hresult 4 ICoreWebView2ServiceWorker**>
	^self invalidCall: _failureCode! !

!ICoreWebView2ServiceWorkerActivatedEventArgs categoriesForMethods!
get_ActiveServiceWorker:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerActivatedEventArgs!private! !
!

!ICoreWebView2ServiceWorkerActivatedEventArgs class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ServiceWorkerActivatedEventArgs'
		ICoreWebView2ServiceWorkerActivatedEventArgs defineTemplate"

	self
		defineFunction: #get_ActiveServiceWorker:
			argumentTypes: 'ICoreWebView2ServiceWorker**'
! !

!ICoreWebView2ServiceWorkerActivatedEventArgs class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

