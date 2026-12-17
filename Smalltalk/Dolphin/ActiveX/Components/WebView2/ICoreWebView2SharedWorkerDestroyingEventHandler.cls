"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2SharedWorkerDestroyingEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2SharedWorkerDestroyingEventHandler guid: ( IID fromString: '{5a459f84-fd04-5cce-a998-6fab56f09eeb}' )!

ICoreWebView2SharedWorkerDestroyingEventHandler comment: '`ICoreWebView2SharedWorkerDestroyingEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2SharedWorkerDestroyingEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(5a459f84-fd04-5cce-a998-6fab56f09eeb)
]
interface ICoreWebView2SharedWorkerDestroyingEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2SharedWorker* sender,
		[in]IUnknown* args);
};
```
'!

!ICoreWebView2SharedWorkerDestroyingEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2SharedWorkerDestroyingEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_Destroying: self token: tokenBuffer!

basicUnregister
	source Remove_Destroying: token! !

!ICoreWebView2SharedWorkerDestroyingEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2SharedWorkerDestroyingEventHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2SharedWorkerDestroyingEventHandler'
		ICoreWebView2SharedWorkerDestroyingEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2SharedWorker* IUnknown*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#sharedWorkerDestroying! !

!ICoreWebView2SharedWorkerDestroyingEventHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

