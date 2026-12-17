"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2SharedWorkerCreatedEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2SharedWorkerCreatedEventHandler guid: ( IID fromString: '{79cb8524-b842-551a-8d31-5f824b6955ed}' )!

ICoreWebView2SharedWorkerCreatedEventHandler comment: '`ICoreWebView2SharedWorkerCreatedEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2SharedWorkerCreatedEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(79cb8524-b842-551a-8d31-5f824b6955ed)
]
interface ICoreWebView2SharedWorkerCreatedEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2SharedWorkerManager* sender,
		[in]ICoreWebView2SharedWorkerCreatedEventArgs* args);
};
```
'!

!ICoreWebView2SharedWorkerCreatedEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2SharedWorkerCreatedEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_SharedWorkerCreated: self token: tokenBuffer!

basicUnregister
	source Remove_SharedWorkerCreated: token! !

!ICoreWebView2SharedWorkerCreatedEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2SharedWorkerCreatedEventHandler class methodsFor!

argsClass
	^ICoreWebView2SharedWorkerCreatedEventArgs!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2SharedWorkerCreatedEventHandler'
		ICoreWebView2SharedWorkerCreatedEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2SharedWorkerManager* ICoreWebView2SharedWorkerCreatedEventArgs*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#sharedWorkerCreated:! !

!ICoreWebView2SharedWorkerCreatedEventHandler class categoriesForMethods!
argsClass!constants!public! !
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

