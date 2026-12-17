"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2DedicatedWorkerCreatedEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2DedicatedWorkerCreatedEventHandler guid: ( IID fromString: '{cba7462c-52c1-5706-8bbc-e9fc36476de4}' )!

ICoreWebView2DedicatedWorkerCreatedEventHandler comment: '`ICoreWebView2DedicatedWorkerCreatedEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2DedicatedWorkerCreatedEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(cba7462c-52c1-5706-8bbc-e9fc36476de4)
]
interface ICoreWebView2DedicatedWorkerCreatedEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2* sender,
		[in]ICoreWebView2DedicatedWorkerCreatedEventArgs* args);
};
```
'!

!ICoreWebView2DedicatedWorkerCreatedEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2DedicatedWorkerCreatedEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_DedicatedWorkerCreated: self token: tokenBuffer!

basicUnregister
	source Remove_DedicatedWorkerCreated: token! !

!ICoreWebView2DedicatedWorkerCreatedEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2DedicatedWorkerCreatedEventHandler class methodsFor!

argsClass
	^ICoreWebView2DedicatedWorkerCreatedEventArgs!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2DedicatedWorkerCreatedEventHandler'
		ICoreWebView2DedicatedWorkerCreatedEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2* ICoreWebView2DedicatedWorkerCreatedEventArgs*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#dedicatedWorkerCreated:! !

!ICoreWebView2DedicatedWorkerCreatedEventHandler class categoriesForMethods!
argsClass!constants!public! !
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

