"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2DedicatedWorkerDestroyingEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2DedicatedWorkerDestroyingEventHandler guid: ( IID fromString: '{72473d5f-cba2-57ca-a42e-03610a349fef}' )!

ICoreWebView2DedicatedWorkerDestroyingEventHandler comment: '`ICoreWebView2DedicatedWorkerDestroyingEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2DedicatedWorkerDestroyingEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(72473d5f-cba2-57ca-a42e-03610a349fef)
]
interface ICoreWebView2DedicatedWorkerDestroyingEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2DedicatedWorker* sender,
		[in]IUnknown* args);
};
```
'!

!ICoreWebView2DedicatedWorkerDestroyingEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2DedicatedWorkerDestroyingEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_Destroying: self token: tokenBuffer!

basicUnregister
	source Remove_Destroying: token! !

!ICoreWebView2DedicatedWorkerDestroyingEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2DedicatedWorkerDestroyingEventHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2DedicatedWorkerDestroyingEventHandler'
		ICoreWebView2DedicatedWorkerDestroyingEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2DedicatedWorker* IUnknown*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#dedicatedWorkerDestroying! !

!ICoreWebView2DedicatedWorkerDestroyingEventHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

