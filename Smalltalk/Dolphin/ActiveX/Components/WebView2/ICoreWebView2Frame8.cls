"Filed out from Dolphin Smalltalk"!

ICoreWebView2Frame7 subclass: #ICoreWebView2Frame8
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2Frame8 guid: ( IID fromString: '{9deff655-e3d5-5b8f-9107-52e66b3ec3fc}' )!

ICoreWebView2Frame8 comment: '`ICoreWebView2Frame8` is a wrapper class for the COM interface ''WebView2.ICoreWebView2Frame8'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(9deff655-e3d5-5b8f-9107-52e66b3ec3fc)
]
interface ICoreWebView2Frame8 : ICoreWebView2Frame7
 {
	[id(0x60080000)]
	HRESULT __stdcall add_DedicatedWorkerCreated(
		[in]ICoreWebView2FrameDedicatedWorkerCreatedEventHandler* eventHandler,
		[out]EventRegistrationToken* token);
	[id(0x60080001)]
	HRESULT __stdcall remove_DedicatedWorkerCreated(
		[in]EventRegistrationToken token);
};
```
'!

!ICoreWebView2Frame8 categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2Frame8 methodsFor!

Add_DedicatedWorkerCreated: eventHandler token: token
	"Private - Invoke the add_DedicatedWorkerCreated() method of the COM object.

		HRESULT __stdcall add_DedicatedWorkerCreated(
			[in]ICoreWebView2FrameDedicatedWorkerCreatedEventHandler* eventHandler,
			[out]EventRegistrationToken* token);"

	<virtual stdcall: hresult 33 ICoreWebView2FrameDedicatedWorkerCreatedEventHandler* sqword*>
	^self invalidCall: _failureCode!

Remove_DedicatedWorkerCreated: token
	"Private - Invoke the remove_DedicatedWorkerCreated() method of the COM object.

		HRESULT __stdcall remove_DedicatedWorkerCreated(
			[in]EventRegistrationToken token);"

	<virtual stdcall: hresult 34 sqword>
	^self invalidCall: _failureCode! !

!ICoreWebView2Frame8 categoriesForMethods!
Add_DedicatedWorkerCreated:token:!**auto generated**!COM Interfaces-ICoreWebView2Frame8!private! !
Remove_DedicatedWorkerCreated:!**auto generated**!COM Interfaces-ICoreWebView2Frame8!private! !
!

!ICoreWebView2Frame8 class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2Frame8'
		ICoreWebView2Frame8 defineTemplate"

	self
		defineFunction: #Add_DedicatedWorkerCreated:token:
			argumentTypes: 'ICoreWebView2FrameDedicatedWorkerCreatedEventHandler* sqword*';
		defineFunction: #Remove_DedicatedWorkerCreated:
			argumentTypes: 'sqword'
! !

!ICoreWebView2Frame8 class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

