"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2ServiceWorkerRegisteredEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ServiceWorkerRegisteredEventHandler guid: ( IID fromString: '{c024c910-4df2-54a3-b5c1-6152ca0e4577}' )!

ICoreWebView2ServiceWorkerRegisteredEventHandler comment: '`ICoreWebView2ServiceWorkerRegisteredEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ServiceWorkerRegisteredEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(c024c910-4df2-54a3-b5c1-6152ca0e4577)
]
interface ICoreWebView2ServiceWorkerRegisteredEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2ServiceWorkerManager* sender,
		[in]ICoreWebView2ServiceWorkerRegisteredEventArgs* args);
};
```
'!

!ICoreWebView2ServiceWorkerRegisteredEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ServiceWorkerRegisteredEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_ServiceWorkerRegistered: self token: tokenBuffer!

basicUnregister
	source Remove_ServiceWorkerRegistered: token! !

!ICoreWebView2ServiceWorkerRegisteredEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2ServiceWorkerRegisteredEventHandler class methodsFor!

argsClass
	^ICoreWebView2ServiceWorkerRegisteredEventArgs!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ServiceWorkerRegisteredEventHandler'
		ICoreWebView2ServiceWorkerRegisteredEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2ServiceWorkerManager* ICoreWebView2ServiceWorkerRegisteredEventArgs*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#serviceWorkerRegistered:! !

!ICoreWebView2ServiceWorkerRegisteredEventHandler class categoriesForMethods!
argsClass!constants!public! !
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

