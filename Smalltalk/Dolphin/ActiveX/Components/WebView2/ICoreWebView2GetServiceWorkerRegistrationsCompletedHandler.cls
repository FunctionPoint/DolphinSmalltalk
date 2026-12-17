"Filed out from Dolphin Smalltalk"!

ICoreWebView2CompletedHandler subclass: #ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler guid: ( IID fromString: '{ea83432f-6528-592f-903b-0917eb0fd9c7}' )!

ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler comment: '`ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(ea83432f-6528-592f-903b-0917eb0fd9c7)
]
interface ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]HRESULT errorCode,
		[in]ICoreWebView2ServiceWorkerRegistrationCollectionView* result);
};
```
'!

!ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler'
		ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler defineTemplate"

	self
		defineFunction: #Invoke:arg:
			argumentTypes: 'hresult ICoreWebView2ServiceWorkerRegistrationCollectionView*'
! !

!ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

