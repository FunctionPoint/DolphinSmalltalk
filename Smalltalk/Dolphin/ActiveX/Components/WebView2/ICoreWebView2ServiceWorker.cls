"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2ServiceWorker
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ServiceWorker guid: ( IID fromString: '{245a7bb7-7c31-582d-95ee-0f2d99d2f5b0}' )!

ICoreWebView2ServiceWorker comment: '`ICoreWebView2ServiceWorker` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ServiceWorker'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(245a7bb7-7c31-582d-95ee-0f2d99d2f5b0)
]
interface ICoreWebView2ServiceWorker : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall ScriptUri(
		[out, retval]LPWSTR* value);
	[id(0x60010001)]
	HRESULT __stdcall add_Destroying(
		[in]ICoreWebView2ServiceWorkerDestroyingEventHandler* eventHandler,
		[out]EventRegistrationToken* token);
	[id(0x60010002)]
	HRESULT __stdcall remove_Destroying(
		[in]EventRegistrationToken token);
	[id(0x60010003)]
	HRESULT __stdcall add_WebMessageReceived(
		[in]ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler* eventHandler,
		[out]EventRegistrationToken* token);
	[id(0x60010004)]
	HRESULT __stdcall remove_WebMessageReceived(
		[in]EventRegistrationToken token);
	[id(0x60010005)]
	HRESULT __stdcall PostWebMessageAsJson(
		[in]LPWSTR webMessageAsJson);
	[id(0x60010006)]
	HRESULT __stdcall PostWebMessageAsString(
		[in]LPWSTR webMessageAsString);
};
```
'!

!ICoreWebView2ServiceWorker categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ServiceWorker methodsFor!

Add_Destroying: eventHandler token: token
	"Private - Invoke the add_Destroying() method of the COM object.

		HRESULT __stdcall add_Destroying(
			[in]ICoreWebView2ServiceWorkerDestroyingEventHandler* eventHandler,
			[out]EventRegistrationToken* token);"

	<virtual stdcall: hresult 5 ICoreWebView2ServiceWorkerDestroyingEventHandler* sqword*>
	^self invalidCall: _failureCode!

Add_WebMessageReceived: eventHandler token: token
	"Private - Invoke the add_WebMessageReceived() method of the COM object.

		HRESULT __stdcall add_WebMessageReceived(
			[in]ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler* eventHandler,
			[out]EventRegistrationToken* token);"

	<virtual stdcall: hresult 7 ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler* sqword*>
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

	<virtual stdcall: hresult 9 lpwstr>
	^self invalidCall: _failureCode!

PostWebMessageAsString: webMessageAsString
	"Private - Invoke the PostWebMessageAsString() method of the COM object.

		HRESULT __stdcall PostWebMessageAsString(
			[in]LPWSTR webMessageAsString);"

	<virtual stdcall: hresult 10 lpwstr>
	^self invalidCall: _failureCode!

Remove_Destroying: token
	"Private - Invoke the remove_Destroying() method of the COM object.

		HRESULT __stdcall remove_Destroying(
			[in]EventRegistrationToken token);"

	<virtual stdcall: hresult 6 sqword>
	^self invalidCall: _failureCode!

Remove_WebMessageReceived: token
	"Private - Invoke the remove_WebMessageReceived() method of the COM object.

		HRESULT __stdcall remove_WebMessageReceived(
			[in]EventRegistrationToken token);"

	<virtual stdcall: hresult 8 sqword>
	^self invalidCall: _failureCode! !

!ICoreWebView2ServiceWorker categoriesForMethods!
Add_Destroying:token:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorker!private! !
Add_WebMessageReceived:token:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorker!private! !
get_ScriptUri:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorker!private! !
PostWebMessageAsJson:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorker!private! !
PostWebMessageAsString:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorker!private! !
Remove_Destroying:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorker!private! !
Remove_WebMessageReceived:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorker!private! !
!

!ICoreWebView2ServiceWorker class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ServiceWorker'
		ICoreWebView2ServiceWorker defineTemplate"

	self
		defineFunction: #get_ScriptUri:
			argumentTypes: 'lpwstr*';
		defineFunction: #Add_Destroying:token:
			argumentTypes: 'ICoreWebView2ServiceWorkerDestroyingEventHandler* sqword*';
		defineFunction: #Remove_Destroying:
			argumentTypes: 'sqword';
		defineFunction: #Add_WebMessageReceived:token:
			argumentTypes: 'ICoreWebView2ServiceWorkerWebMessageReceivedEventHandler* sqword*';
		defineFunction: #Remove_WebMessageReceived:
			argumentTypes: 'sqword';
		defineFunction: #PostWebMessageAsJson:
			argumentTypes: 'lpwstr';
		defineFunction: #PostWebMessageAsString:
			argumentTypes: 'lpwstr'
! !

!ICoreWebView2ServiceWorker class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

