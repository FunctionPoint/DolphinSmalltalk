"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2ServiceWorkerActivatedEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ServiceWorkerActivatedEventHandler guid: ( IID fromString: '{ecaa9897-769d-5ece-a1e5-8859818caf86}' )!

ICoreWebView2ServiceWorkerActivatedEventHandler comment: '`ICoreWebView2ServiceWorkerActivatedEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ServiceWorkerActivatedEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(ecaa9897-769d-5ece-a1e5-8859818caf86)
]
interface ICoreWebView2ServiceWorkerActivatedEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2ServiceWorkerRegistration* sender,
		[in]ICoreWebView2ServiceWorkerActivatedEventArgs* args);
};
```
'!

!ICoreWebView2ServiceWorkerActivatedEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ServiceWorkerActivatedEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_ServiceWorkerActivated: self token: tokenBuffer!

basicUnregister
	source Remove_ServiceWorkerActivated: token! !

!ICoreWebView2ServiceWorkerActivatedEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2ServiceWorkerActivatedEventHandler class methodsFor!

argsClass
	^ICoreWebView2ServiceWorkerActivatedEventArgs!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ServiceWorkerActivatedEventHandler'
		ICoreWebView2ServiceWorkerActivatedEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2ServiceWorkerRegistration* ICoreWebView2ServiceWorkerActivatedEventArgs*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#serviceWorkerActivated:! !

!ICoreWebView2ServiceWorkerActivatedEventHandler class categoriesForMethods!
argsClass!constants!public! !
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

