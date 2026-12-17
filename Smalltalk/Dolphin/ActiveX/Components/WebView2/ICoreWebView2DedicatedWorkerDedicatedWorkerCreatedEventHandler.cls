"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler guid: ( IID fromString: '{a85b1b35-f6d7-5ae6-9fd7-57905deff79f}' )!

ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler comment: '`ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(a85b1b35-f6d7-5ae6-9fd7-57905deff79f)
]
interface ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2DedicatedWorker* sender,
		[in]ICoreWebView2DedicatedWorkerCreatedEventArgs* args);
};
```
'!

!ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_DedicatedWorkerCreated: self token: tokenBuffer!

basicUnregister
	source Remove_DedicatedWorkerCreated: token! !

!ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler class methodsFor!

argsClass
	^ICoreWebView2DedicatedWorkerCreatedEventArgs!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler'
		ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2DedicatedWorker* ICoreWebView2DedicatedWorkerCreatedEventArgs*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#dedicatedWorkerDedicatedWorkerCreated:! !

!ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler class categoriesForMethods!
argsClass!constants!public! !
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

