"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2ServiceWorkerManager
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ServiceWorkerManager guid: ( IID fromString: '{a2d52fd4-9b10-5971-8499-c67d1560f47a}' )!

ICoreWebView2ServiceWorkerManager comment: '`ICoreWebView2ServiceWorkerManager` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ServiceWorkerManager'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(a2d52fd4-9b10-5971-8499-c67d1560f47a)
]
interface ICoreWebView2ServiceWorkerManager : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall add_ServiceWorkerRegistered(
		[in]ICoreWebView2ServiceWorkerRegisteredEventHandler* eventHandler,
		[out]EventRegistrationToken* token);
	[id(0x60010001)]
	HRESULT __stdcall remove_ServiceWorkerRegistered(
		[in]EventRegistrationToken token);
	[id(0x60010002)]
	HRESULT __stdcall GetServiceWorkerRegistrations(
		[in]ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler* handler);
	[id(0x60010003)]
	HRESULT __stdcall GetServiceWorkerRegistrationsForScope(
		[in]LPWSTR ScopeUri,
		[in]ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler* handler);
};
```
'!

!ICoreWebView2ServiceWorkerManager categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ServiceWorkerManager methodsFor!

Add_ServiceWorkerRegistered: eventHandler token: token
	"Private - Invoke the add_ServiceWorkerRegistered() method of the COM object.

		HRESULT __stdcall add_ServiceWorkerRegistered(
			[in]ICoreWebView2ServiceWorkerRegisteredEventHandler* eventHandler,
			[out]EventRegistrationToken* token);"

	<virtual stdcall: hresult 4 ICoreWebView2ServiceWorkerRegisteredEventHandler* sqword*>
	^self invalidCall: _failureCode!

GetServiceWorkerRegistrations: handler
	"Private - Invoke the GetServiceWorkerRegistrations() method of the COM object.

		HRESULT __stdcall GetServiceWorkerRegistrations(
			[in]ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler* handler);"

	<virtual stdcall: hresult 6 ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler*>
	^self invalidCall: _failureCode!

GetServiceWorkerRegistrationsForScope: scopeUri handler: handler
	"Private - Invoke the GetServiceWorkerRegistrationsForScope() method of the COM object.

		HRESULT __stdcall GetServiceWorkerRegistrationsForScope(
			[in]LPWSTR ScopeUri,
			[in]ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler* handler);"

	<virtual stdcall: hresult 7 lpwstr ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler*>
	^self invalidCall: _failureCode!

Remove_ServiceWorkerRegistered: token
	"Private - Invoke the remove_ServiceWorkerRegistered() method of the COM object.

		HRESULT __stdcall remove_ServiceWorkerRegistered(
			[in]EventRegistrationToken token);"

	<virtual stdcall: hresult 5 sqword>
	^self invalidCall: _failureCode! !

!ICoreWebView2ServiceWorkerManager categoriesForMethods!
Add_ServiceWorkerRegistered:token:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerManager!private! !
GetServiceWorkerRegistrations:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerManager!private! !
GetServiceWorkerRegistrationsForScope:handler:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerManager!private! !
Remove_ServiceWorkerRegistered:!**auto generated**!COM Interfaces-ICoreWebView2ServiceWorkerManager!private! !
!

!ICoreWebView2ServiceWorkerManager class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ServiceWorkerManager'
		ICoreWebView2ServiceWorkerManager defineTemplate"

	self
		defineFunction: #Add_ServiceWorkerRegistered:token:
			argumentTypes: 'ICoreWebView2ServiceWorkerRegisteredEventHandler* sqword*';
		defineFunction: #Remove_ServiceWorkerRegistered:
			argumentTypes: 'sqword';
		defineFunction: #GetServiceWorkerRegistrations:
			argumentTypes: 'ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler*';
		defineFunction: #GetServiceWorkerRegistrationsForScope:handler:
			argumentTypes: 'lpwstr ICoreWebView2GetServiceWorkerRegistrationsCompletedHandler*'
! !

!ICoreWebView2ServiceWorkerManager class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

