"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2ServiceWorkerDestroyingEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ServiceWorkerDestroyingEventHandler guid: ( IID fromString: '{c7528449-5674-5e34-b990-ff4cef046214}' )!

ICoreWebView2ServiceWorkerDestroyingEventHandler comment: '`ICoreWebView2ServiceWorkerDestroyingEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ServiceWorkerDestroyingEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(c7528449-5674-5e34-b990-ff4cef046214)
]
interface ICoreWebView2ServiceWorkerDestroyingEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2ServiceWorker* sender,
		[in]IUnknown* args);
};
```
'!

!ICoreWebView2ServiceWorkerDestroyingEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ServiceWorkerDestroyingEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_Destroying: self token: tokenBuffer!

basicUnregister
	source Remove_Destroying: token! !

!ICoreWebView2ServiceWorkerDestroyingEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2ServiceWorkerDestroyingEventHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ServiceWorkerDestroyingEventHandler'
		ICoreWebView2ServiceWorkerDestroyingEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2ServiceWorker* IUnknown*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#serviceWorkerDestroying! !

!ICoreWebView2ServiceWorkerDestroyingEventHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

