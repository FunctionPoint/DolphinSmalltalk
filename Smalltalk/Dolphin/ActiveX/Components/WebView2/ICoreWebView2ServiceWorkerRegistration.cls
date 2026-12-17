"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2ServiceWorkerRegistration
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ServiceWorkerRegistration guid: ( IID fromString: '{06003f5e-af92-5e7e-b497-3fa167dd37c2}' )!

ICoreWebView2ServiceWorkerRegistration comment: '`ICoreWebView2ServiceWorkerRegistration` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ServiceWorkerRegistration'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(06003f5e-af92-5e7e-b497-3fa167dd37c2)
]
interface ICoreWebView2ServiceWorkerRegistration : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall ActiveServiceWorker(
		[out, retval]ICoreWebView2ServiceWorker** value);
	[id(0x60010001), propget]
	HRESULT __stdcall origin(
		[out, retval]LPWSTR* value);
	[id(0x60010002), propget]
	HRESULT __stdcall ScopeUri(
		[out, retval]LPWSTR* value);
	[id(0x60010003), propget]
	HRESULT __stdcall TopLevelOrigin(
		[out, retval]LPWSTR* value);
	[id(0x60010004)]
	HRESULT __stdcall add_ServiceWorkerActivated(
		[in]ICoreWebView2ServiceWorkerActivatedEventHandler* eventHandler,
		[out]EventRegistrationToken* token);
	[id(0x60010005)]
	HRESULT __stdcall remove_ServiceWorkerActivated(
		[in]EventRegistrationToken token);
	[id(0x60010006)]
	HRESULT __stdcall add_Unregistering(
		[in]ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler* eventHandler,
		[out]EventRegistrationToken* token);
	[id(0x60010007)]
	HRESULT __stdcall remove_Unregistering(
		[in]EventRegistrationToken token);
};
```
'!

!ICoreWebView2ServiceWorkerRegistration categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ServiceWorkerRegistration methodsFor!

Add_ServiceWorkerActivated: eventHandler token: token
	"Private - Invoke the add_ServiceWorkerActivated() method of the COM object.

		HRESULT __stdcall add_ServiceWorkerActivated(
			[in]ICoreWebView2ServiceWorkerActivatedEventHandler* eventHandler,
			[out]EventRegistrationToken* token);"

	<virtual stdcall: hresult 8 ICoreWebView2ServiceWorkerActivatedEventHandler* sqword*>
	^self invalidCall: _failureCode!

Add_Unregistering: eventHandler token: token
	"Private - Invoke the add_Unregistering() method of the COM object.

		HRESULT __stdcall add_Unregistering(
			[in]ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler* eventHandler,
			[out]EventRegistrationToken* token);"

	<virtual stdcall: hresult 10 ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler* sqword*>
	^self invalidCall: _failureCode!

get_ActiveServiceWorker: value
	"Private - Get the value of the 'ActiveServiceWorker' property of the receiver.

		HRESULT __stdcall ActiveServiceWorker(
			[out, retval]ICoreWebView2ServiceWorker** value);"

	<virtual stdcall: hresult 4 ICoreWebView2ServiceWorker**>
	^self invalidCall: _failureCode!

get_origin: value
	"Private - Get the value of the 'origin' property of the receiver.

		HRESULT __stdcall origin(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 5 lpwstr*>
	^self invalidCall: _failureCode!

get_ScopeUri: value
	"Private - Get the value of the 'ScopeUri' property of the receiver.

		HRESULT __stdcall ScopeUri(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 6 lpwstr*>
	^self invalidCall: _failureCode!

get_TopLevelOrigin: value
	"Private - Get the value of the 'TopLevelOrigin' property of the receiver.

		HRESULT __stdcall TopLevelOrigin(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 7 lpwstr*>
	^self invalidCall: _failureCode!

Remove_ServiceWorkerActivated: token
	"Private - Invoke the remove_ServiceWorkerActivated() method of the COM object.

		HRESULT __stdcall remove_ServiceWorkerActivated(
			[in]EventRegistrationToken token);"

	<virtual stdcall: hresult 9 sqword>
	^self invalidCall: _failureCode!

Remove_Unregistering: token
	"Private - Invoke the remove_Unregistering() method of the COM object.

		HRESULT __stdcall remove_Unregistering(
			[in]EventRegistrationToken token);"

	<virtual stdcall: hresult 11 sqword>
	^self invalidCall: _failureCode! !

!ICoreWebView2ServiceWorkerRegistration categoriesForMethods!
Add_ServiceWorkerActivated:token:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerRegistration!private! !
Add_Unregistering:token:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerRegistration!private! !
get_ActiveServiceWorker:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerRegistration!private! !
get_origin:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerRegistration!private! !
get_ScopeUri:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerRegistration!private! !
get_TopLevelOrigin:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerRegistration!private! !
Remove_ServiceWorkerActivated:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerRegistration!private! !
Remove_Unregistering:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerRegistration!private! !
!

!ICoreWebView2ServiceWorkerRegistration class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ServiceWorkerRegistration'
		ICoreWebView2ServiceWorkerRegistration defineTemplate"

	self
		defineFunction: #get_ActiveServiceWorker:
			argumentTypes: 'ICoreWebView2ServiceWorker**';
		defineFunction: #get_origin:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_ScopeUri:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_TopLevelOrigin:
			argumentTypes: 'lpwstr*';
		defineFunction: #Add_ServiceWorkerActivated:token:
			argumentTypes: 'ICoreWebView2ServiceWorkerActivatedEventHandler* sqword*';
		defineFunction: #Remove_ServiceWorkerActivated:
			argumentTypes: 'sqword';
		defineFunction: #Add_Unregistering:token:
			argumentTypes: 'ICoreWebView2ServiceWorkerRegistrationUnregisteringEventHandler* sqword*';
		defineFunction: #Remove_Unregistering:
			argumentTypes: 'sqword'
! !

!ICoreWebView2ServiceWorkerRegistration class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

