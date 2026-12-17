"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler guid: ( IID fromString: '{b366218b-0bb8-58a3-ac33-f40a2235366e}' )!

ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler comment: '`ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(b366218b-0bb8-58a3-ac33-f40a2235366e)
]
interface ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2DedicatedWorker* sender,
		[in]ICoreWebView2WebMessageReceivedEventArgs* args);
};
```
'!

!ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_WebMessageReceived: self token: tokenBuffer!

basicUnregister
	source Remove_WebMessageReceived: token! !

!ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler class methodsFor!

argsClass
	^ICoreWebView2WebMessageReceivedEventArgs!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler'
		ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2DedicatedWorker* ICoreWebView2WebMessageReceivedEventArgs*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#dedicatedWorkerWebMessageReceived:! !

!ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler class categoriesForMethods!
argsClass!constants!public! !
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

