"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler guid: ( IID fromString: '{bec01d14-6ad9-5257-9ff6-84f01baa0cca}' )!

ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler comment: '`ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(bec01d14-6ad9-5257-9ff6-84f01baa0cca)
]
interface ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2ServiceWorkerRegistration* sender,
		[in]IUnknown* args);
};
```
'!

!ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_Unregistering: self token: tokenBuffer!

basicUnregister
	source Remove_Unregistering: token! !

!ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler'
		ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2ServiceWorkerRegistration* IUnknown*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#serviceWorkerRegistrationUnregistering! !

!ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

