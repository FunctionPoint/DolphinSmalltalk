"Filed out from Dolphin Smalltalk"!

ICoreWebView2_28 subclass: #ICoreWebView2_29
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2_29 guid: ( IID fromString: '{650f917e-cc16-5c8c-9287-b0bbc8a4ab2c}' )!

ICoreWebView2_29 comment: '`ICoreWebView2_29` is a wrapper class for the COM interface ''WebView2.ICoreWebView2_29'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(650f917e-cc16-5c8c-9287-b0bbc8a4ab2c)
]
interface ICoreWebView2_29 : ICoreWebView2_28
 {
	[id(0x601d0000)]
	HRESULT __stdcall add_DedicatedWorkerCreated(
		[in]ICoreWebView2DedicatedWorkerCreatedEventHandler* eventHandler,
		[out]EventRegistrationToken* token);
	[id(0x601d0001)]
	HRESULT __stdcall remove_DedicatedWorkerCreated(
		[in]EventRegistrationToken token);
};
```
'!

!ICoreWebView2_29 categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2_29 methodsFor!

Add_DedicatedWorkerCreated: eventHandler token: token
	"Private - Invoke the add_DedicatedWorkerCreated() method of the COM object.

		HRESULT __stdcall add_DedicatedWorkerCreated(
			[in]ICoreWebView2DedicatedWorkerCreatedEventHandler* eventHandler,
			[out]EventRegistrationToken* token);"

	<virtual stdcall: hresult 137 ICoreWebView2DedicatedWorkerCreatedEventHandler* sqword*>
	^self invalidCall: _failureCode!

Remove_DedicatedWorkerCreated: token
	"Private - Invoke the remove_DedicatedWorkerCreated() method of the COM object.

		HRESULT __stdcall remove_DedicatedWorkerCreated(
			[in]EventRegistrationToken token);"

	<virtual stdcall: hresult 138 sqword>
	^self invalidCall: _failureCode! !

!ICoreWebView2_29 categoriesForMethods!
Add_DedicatedWorkerCreated:token:!**auto generated**!COM Interfaces-ICoreWebView2_29!private! !
Remove_DedicatedWorkerCreated:!**auto generated**!COM Interfaces-ICoreWebView2_29!private! !
!

!ICoreWebView2_29 class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2_29'
		ICoreWebView2_29 defineTemplate"

	self
		defineFunction: #Add_DedicatedWorkerCreated:token:
			argumentTypes: 'ICoreWebView2DedicatedWorkerCreatedEventHandler* sqword*';
		defineFunction: #Remove_DedicatedWorkerCreated:
			argumentTypes: 'sqword'
! !

!ICoreWebView2_29 class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

