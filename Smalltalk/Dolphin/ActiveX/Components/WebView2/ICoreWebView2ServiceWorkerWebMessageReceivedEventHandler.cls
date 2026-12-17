"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler guid: ( IID fromString: '{65f0a1a6-a295-5a9f-8041-70db71566f98}' )!

ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler comment: '`ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(65f0a1a6-a295-5a9f-8041-70db71566f98)
]
interface ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2ServiceWorker* sender,
		[in]ICoreWebView2WebMessageReceivedEventArgs* args);
};
```
'!

!ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_WebMessageReceived: self token: tokenBuffer!

basicUnregister
	source Remove_WebMessageReceived: token! !

!ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler class methodsFor!

argsClass
	^ICoreWebView2WebMessageReceivedEventArgs!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler'
		ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2ServiceWorker* ICoreWebView2WebMessageReceivedEventArgs*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#serviceWorkerWebMessageReceived:! !

!ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler class categoriesForMethods!
argsClass!constants!public! !
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

