"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2SharedWorker
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2SharedWorker guid: ( IID fromString: '{bcd39c8d-48bb-5f1b-be22-89f9c0c4484a}' )!

ICoreWebView2SharedWorker comment: '`ICoreWebView2SharedWorker` is a wrapper class for the COM interface ''WebView2.ICoreWebView2SharedWorker'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(bcd39c8d-48bb-5f1b-be22-89f9c0c4484a)
]
interface ICoreWebView2SharedWorker : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall origin(
		[out, retval]LPWSTR* value);
	[id(0x60010001), propget]
	HRESULT __stdcall ScriptUri(
		[out, retval]LPWSTR* value);
	[id(0x60010002), propget]
	HRESULT __stdcall TopLevelOrigin(
		[out, retval]LPWSTR* value);
	[id(0x60010003)]
	HRESULT __stdcall add_Destroying(
		[in]ICoreWebView2SharedWorkerDestroyingEventHandler* eventHandler,
		[out]EventRegistrationToken* token);
	[id(0x60010004)]
	HRESULT __stdcall remove_Destroying(
		[in]EventRegistrationToken token);
};
```
'!

!ICoreWebView2SharedWorker categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2SharedWorker methodsFor!

Add_Destroying: eventHandler token: token
	"Private - Invoke the add_Destroying() method of the COM object.

		HRESULT __stdcall add_Destroying(
			[in]ICoreWebView2SharedWorkerDestroyingEventHandler* eventHandler,
			[out]EventRegistrationToken* token);"

	<virtual stdcall: hresult 7 ICoreWebView2SharedWorkerDestroyingEventHandler* sqword*>
	^self invalidCall: _failureCode!

get_origin: value
	"Private - Get the value of the 'origin' property of the receiver.

		HRESULT __stdcall origin(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 4 lpwstr*>
	^self invalidCall: _failureCode!

get_ScriptUri: value
	"Private - Get the value of the 'ScriptUri' property of the receiver.

		HRESULT __stdcall ScriptUri(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 5 lpwstr*>
	^self invalidCall: _failureCode!

get_TopLevelOrigin: value
	"Private - Get the value of the 'TopLevelOrigin' property of the receiver.

		HRESULT __stdcall TopLevelOrigin(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 6 lpwstr*>
	^self invalidCall: _failureCode!

Remove_Destroying: token
	"Private - Invoke the remove_Destroying() method of the COM object.

		HRESULT __stdcall remove_Destroying(
			[in]EventRegistrationToken token);"

	<virtual stdcall: hresult 8 sqword>
	^self invalidCall: _failureCode! !

!ICoreWebView2SharedWorker categoriesForMethods!
Add_Destroying:token:!**auto generated**!COM Interfaces-ICoreWebView2SharedWorker!private! !
get_origin:!**auto generated**!COM Interfaces-ICoreWebView2SharedWorker!private! !
get_ScriptUri:!**auto generated**!COM Interfaces-ICoreWebView2SharedWorker!private! !
get_TopLevelOrigin:!**auto generated**!COM Interfaces-ICoreWebView2SharedWorker!private! !
Remove_Destroying:!**auto generated**!COM Interfaces-ICoreWebView2SharedWorker!private! !
!

!ICoreWebView2SharedWorker class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2SharedWorker'
		ICoreWebView2SharedWorker defineTemplate"

	self
		defineFunction: #get_origin:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_ScriptUri:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_TopLevelOrigin:
			argumentTypes: 'lpwstr*';
		defineFunction: #Add_Destroying:token:
			argumentTypes: 'ICoreWebView2SharedWorkerDestroyingEventHandler* sqword*';
		defineFunction: #Remove_Destroying:
			argumentTypes: 'sqword'
! !

!ICoreWebView2SharedWorker class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

