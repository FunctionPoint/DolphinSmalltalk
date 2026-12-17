"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2FrameDedicatedWorkerCreatedEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2FrameDedicatedWorkerCreatedEventHandler guid: ( IID fromString: '{3e28d307-9d58-5306-8097-a79301de4f05}' )!

ICoreWebView2FrameDedicatedWorkerCreatedEventHandler comment: '`ICoreWebView2FrameDedicatedWorkerCreatedEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2FrameDedicatedWorkerCreatedEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(3e28d307-9d58-5306-8097-a79301de4f05)
]
interface ICoreWebView2FrameDedicatedWorkerCreatedEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2Frame* sender,
		[in]ICoreWebView2DedicatedWorkerCreatedEventArgs* args);
};
```
'!

!ICoreWebView2FrameDedicatedWorkerCreatedEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2FrameDedicatedWorkerCreatedEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_DedicatedWorkerCreated: self token: tokenBuffer!

basicUnregister
	source Remove_DedicatedWorkerCreated: token! !

!ICoreWebView2FrameDedicatedWorkerCreatedEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2FrameDedicatedWorkerCreatedEventHandler class methodsFor!

argsClass
	^ICoreWebView2DedicatedWorkerCreatedEventArgs!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2FrameDedicatedWorkerCreatedEventHandler'
		ICoreWebView2FrameDedicatedWorkerCreatedEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2Frame* ICoreWebView2DedicatedWorkerCreatedEventArgs*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#frameDedicatedWorkerCreated:! !

!ICoreWebView2FrameDedicatedWorkerCreatedEventHandler class categoriesForMethods!
argsClass!constants!public! !
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

