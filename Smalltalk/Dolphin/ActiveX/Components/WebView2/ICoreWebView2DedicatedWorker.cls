"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2DedicatedWorker
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2DedicatedWorker guid: ( IID fromString: '{66833876-edba-5a60-8508-7da64504a9d2}' )!

ICoreWebView2DedicatedWorker comment: '`ICoreWebView2DedicatedWorker` is a wrapper class for the COM interface ''WebView2.ICoreWebView2DedicatedWorker'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(66833876-edba-5a60-8508-7da64504a9d2)
]
interface ICoreWebView2DedicatedWorker : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall ScriptUri(
		[out, retval]LPWSTR* value);
	[id(0x60010001)]
	HRESULT __stdcall add_DedicatedWorkerCreated(
		[in]ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler* eventHandler,
		[out]EventRegistrationToken* token);
	[id(0x60010002)]
	HRESULT __stdcall remove_DedicatedWorkerCreated(
		[in]EventRegistrationToken token);
	[id(0x60010003)]
	HRESULT __stdcall add_Destroying(
		[in]ICoreWebView2DedicatedWorkerDestroyingEventHandler* eventHandler,
		[out]EventRegistrationToken* token);
	[id(0x60010004)]
	HRESULT __stdcall remove_Destroying(
		[in]EventRegistrationToken token);
	[id(0x60010005)]
	HRESULT __stdcall add_WebMessageReceived(
		[in]ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler* eventHandler,
		[out]EventRegistrationToken* token);
	[id(0x60010006)]
	HRESULT __stdcall remove_WebMessageReceived(
		[in]EventRegistrationToken token);
	[id(0x60010007)]
	HRESULT __stdcall PostWebMessageAsJson(
		[in]LPWSTR webMessageAsJson);
	[id(0x60010008)]
	HRESULT __stdcall PostWebMessageAsString(
		[in]LPWSTR webMessageAsString);
};
```
'!

!ICoreWebView2DedicatedWorker categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2DedicatedWorker methodsFor!

Add_DedicatedWorkerCreated: eventHandler token: token
	"Private - Invoke the add_DedicatedWorkerCreated() method of the COM object.

		HRESULT __stdcall add_DedicatedWorkerCreated(
			[in]ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler* eventHandler,
			[out]EventRegistrationToken* token);"

	<virtual stdcall: hresult 5 ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler* sqword*>
	^self invalidCall: _failureCode!

Add_Destroying: eventHandler token: token
	"Private - Invoke the add_Destroying() method of the COM object.

		HRESULT __stdcall add_Destroying(
			[in]ICoreWebView2DedicatedWorkerDestroyingEventHandler* eventHandler,
			[out]EventRegistrationToken* token);"

	<virtual stdcall: hresult 7 ICoreWebView2DedicatedWorkerDestroyingEventHandler* sqword*>
	^self invalidCall: _failureCode!

Add_WebMessageReceived: eventHandler token: token
	"Private - Invoke the add_WebMessageReceived() method of the COM object.

		HRESULT __stdcall add_WebMessageReceived(
			[in]ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler* eventHandler,
			[out]EventRegistrationToken* token);"

	<virtual stdcall: hresult 9 ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler* sqword*>
	^self invalidCall: _failureCode!

get_ScriptUri: value
	"Private - Get the value of the 'ScriptUri' property of the receiver.

		HRESULT __stdcall ScriptUri(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 4 lpwstr*>
	^self invalidCall: _failureCode!

PostWebMessageAsJson: webMessageAsJson
	"Private - Invoke the PostWebMessageAsJson() method of the COM object.

		HRESULT __stdcall PostWebMessageAsJson(
			[in]LPWSTR webMessageAsJson);"

	<virtual stdcall: hresult 11 lpwstr>
	^self invalidCall: _failureCode!

PostWebMessageAsString: webMessageAsString
	"Private - Invoke the PostWebMessageAsString() method of the COM object.

		HRESULT __stdcall PostWebMessageAsString(
			[in]LPWSTR webMessageAsString);"

	<virtual stdcall: hresult 12 lpwstr>
	^self invalidCall: _failureCode!

Remove_DedicatedWorkerCreated: token
	"Private - Invoke the remove_DedicatedWorkerCreated() method of the COM object.

		HRESULT __stdcall remove_DedicatedWorkerCreated(
			[in]EventRegistrationToken token);"

	<virtual stdcall: hresult 6 sqword>
	^self invalidCall: _failureCode!

Remove_Destroying: token
	"Private - Invoke the remove_Destroying() method of the COM object.

		HRESULT __stdcall remove_Destroying(
			[in]EventRegistrationToken token);"

	<virtual stdcall: hresult 8 sqword>
	^self invalidCall: _failureCode!

Remove_WebMessageReceived: token
	"Private - Invoke the remove_WebMessageReceived() method of the COM object.

		HRESULT __stdcall remove_WebMessageReceived(
			[in]EventRegistrationToken token);"

	<virtual stdcall: hresult 10 sqword>
	^self invalidCall: _failureCode! !

!ICoreWebView2DedicatedWorker categoriesForMethods!
Add_DedicatedWorkerCreated:token:!**auto generated**!COM Interfaces-ICoreWebView2DedicatedWorker!private! !
Add_Destroying:token:!**auto generated**!COM Interfaces-ICoreWebView2DedicatedWorker!private! !
Add_WebMessageReceived:token:!**auto generated**!COM Interfaces-ICoreWebView2DedicatedWorker!private! !
get_ScriptUri:!**auto generated**!COM Interfaces-ICoreWebView2DedicatedWorker!private! !
PostWebMessageAsJson:!**auto generated**!COM Interfaces-ICoreWebView2DedicatedWorker!private! !
PostWebMessageAsString:!**auto generated**!COM Interfaces-ICoreWebView2DedicatedWorker!private! !
Remove_DedicatedWorkerCreated:!**auto generated**!COM Interfaces-ICoreWebView2DedicatedWorker!private! !
Remove_Destroying:!**auto generated**!COM Interfaces-ICoreWebView2DedicatedWorker!private! !
Remove_WebMessageReceived:!**auto generated**!COM Interfaces-ICoreWebView2DedicatedWorker!private! !
!

!ICoreWebView2DedicatedWorker class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2DedicatedWorker'
		ICoreWebView2DedicatedWorker defineTemplate"

	self
		defineFunction: #get_ScriptUri:
			argumentTypes: 'lpwstr*';
		defineFunction: #Add_DedicatedWorkerCreated:token:
			argumentTypes: 'ICoreWebView2DedicatedWorkerDedicatedWorkerCreatedEventHandler* sqword*';
		defineFunction: #Remove_DedicatedWorkerCreated:
			argumentTypes: 'sqword';
		defineFunction: #Add_Destroying:token:
			argumentTypes: 'ICoreWebView2DedicatedWorkerDestroyingEventHandler* sqword*';
		defineFunction: #Remove_Destroying:
			argumentTypes: 'sqword';
		defineFunction: #Add_WebMessageReceived:token:
			argumentTypes: 'ICoreWebView2DedicatedWorkerWebMessageReceivedEventHandler* sqword*';
		defineFunction: #Remove_WebMessageReceived:
			argumentTypes: 'sqword';
		defineFunction: #PostWebMessageAsJson:
			argumentTypes: 'lpwstr';
		defineFunction: #PostWebMessageAsString:
			argumentTypes: 'lpwstr'
! !

!ICoreWebView2DedicatedWorker class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

