"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventArgs subclass: #ICoreWebView2ServiceWorkerRegisteredEventArgs
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ServiceWorkerRegisteredEventArgs guid: ( IID fromString: '{c6172932-407a-553b-b4d1-cdd12605eb6a}' )!

ICoreWebView2ServiceWorkerRegisteredEventArgs comment: '`ICoreWebView2ServiceWorkerRegisteredEventArgs` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ServiceWorkerRegisteredEventArgs'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(c6172932-407a-553b-b4d1-cdd12605eb6a)
]
interface ICoreWebView2ServiceWorkerRegisteredEventArgs : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall ServiceWorkerRegistration(
		[out, retval]ICoreWebView2ServiceWorkerRegistration** value);
};
```
'!

!ICoreWebView2ServiceWorkerRegisteredEventArgs categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ServiceWorkerRegisteredEventArgs methodsFor!

get_ServiceWorkerRegistration: value
	"Private - Get the value of the 'ServiceWorkerRegistration' property of the receiver.

		HRESULT __stdcall ServiceWorkerRegistration(
			[out, retval]ICoreWebView2ServiceWorkerRegistration** value);"

	<virtual stdcall: hresult 4 ICoreWebView2ServiceWorkerRegistration**>
	^self invalidCall: _failureCode! !

!ICoreWebView2ServiceWorkerRegisteredEventArgs categoriesForMethods!
get_ServiceWorkerRegistration:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerRegisteredEventArgs!private! !
!

!ICoreWebView2ServiceWorkerRegisteredEventArgs class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ServiceWorkerRegisteredEventArgs'
		ICoreWebView2ServiceWorkerRegisteredEventArgs defineTemplate"

	self
		defineFunction: #get_ServiceWorkerRegistration:
			argumentTypes: 'ICoreWebView2ServiceWorkerRegistration**'
! !

!ICoreWebView2ServiceWorkerRegisteredEventArgs class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

