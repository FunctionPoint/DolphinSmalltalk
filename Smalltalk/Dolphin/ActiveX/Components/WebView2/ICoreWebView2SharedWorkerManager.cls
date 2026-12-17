"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2SharedWorkerManager
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2SharedWorkerManager guid: ( IID fromString: '{9b897103-d035-551f-892e-3e8f2916d03e}' )!

ICoreWebView2SharedWorkerManager comment: '`ICoreWebView2SharedWorkerManager` is a wrapper class for the COM interface ''WebView2.ICoreWebView2SharedWorkerManager'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(9b897103-d035-551f-892e-3e8f2916d03e)
]
interface ICoreWebView2SharedWorkerManager : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall add_SharedWorkerCreated(
		[in]ICoreWebView2SharedWorkerCreatedEventHandler* eventHandler,
		[out]EventRegistrationToken* token);
	[id(0x60010001)]
	HRESULT __stdcall remove_SharedWorkerCreated(
		[in]EventRegistrationToken token);
	[id(0x60010002)]
	HRESULT __stdcall GetSharedWorkers(
		[in]ICoreWebView2GetSharedWorkersCompletedHandler* handler);
};
```
'!

!ICoreWebView2SharedWorkerManager categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2SharedWorkerManager methodsFor!

Add_SharedWorkerCreated: eventHandler token: token
	"Private - Invoke the add_SharedWorkerCreated() method of the COM object.

		HRESULT __stdcall add_SharedWorkerCreated(
			[in]ICoreWebView2SharedWorkerCreatedEventHandler* eventHandler,
			[out]EventRegistrationToken* token);"

	<virtual stdcall: hresult 4 ICoreWebView2SharedWorkerCreatedEventHandler* sqword*>
	^self invalidCall: _failureCode!

GetSharedWorkers: handler
	"Private - Invoke the GetSharedWorkers() method of the COM object.

		HRESULT __stdcall GetSharedWorkers(
			[in]ICoreWebView2GetSharedWorkersCompletedHandler* handler);"

	<virtual stdcall: hresult 6 ICoreWebView2GetSharedWorkersCompletedHandler*>
	^self invalidCall: _failureCode!

Remove_SharedWorkerCreated: token
	"Private - Invoke the remove_SharedWorkerCreated() method of the COM object.

		HRESULT __stdcall remove_SharedWorkerCreated(
			[in]EventRegistrationToken token);"

	<virtual stdcall: hresult 5 sqword>
	^self invalidCall: _failureCode! !

!ICoreWebView2SharedWorkerManager categoriesForMethods!
Add_SharedWorkerCreated:token:!**auto generated**!COM Interfaces-ICoreWebView2SharedWorkerManager!private! !
GetSharedWorkers:!**auto generated**!COM Interfaces-ICoreWebView2SharedWorkerManager!private! !
Remove_SharedWorkerCreated:!**auto generated**!COM Interfaces-ICoreWebView2SharedWorkerManager!private! !
!

!ICoreWebView2SharedWorkerManager class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2SharedWorkerManager'
		ICoreWebView2SharedWorkerManager defineTemplate"

	self
		defineFunction: #Add_SharedWorkerCreated:token:
			argumentTypes: 'ICoreWebView2SharedWorkerCreatedEventHandler* sqword*';
		defineFunction: #Remove_SharedWorkerCreated:
			argumentTypes: 'sqword';
		defineFunction: #GetSharedWorkers:
			argumentTypes: 'ICoreWebView2GetSharedWorkersCompletedHandler*'
! !

!ICoreWebView2SharedWorkerManager class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

