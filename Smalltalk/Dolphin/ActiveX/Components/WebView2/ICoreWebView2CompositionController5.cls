"Filed out from Dolphin Smalltalk"!

ICoreWebView2CompositionController4 subclass: #ICoreWebView2CompositionController5
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2CompositionController5 guid: ( IID fromString: '{8d0f82eb-7c33-5a4c-9108-84ca28ccc3b4}' )!

ICoreWebView2CompositionController5 comment: '`ICoreWebView2CompositionController5` is a wrapper class for the COM interface ''WebView2.ICoreWebView2CompositionController5'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(8d0f82eb-7c33-5a4c-9108-84ca28ccc3b4)
]
interface ICoreWebView2CompositionController5 : ICoreWebView2CompositionController4
 {
	[id(0x60050000)]
	HRESULT __stdcall add_DragStarting(
		[in]ICoreWebView2DragStartingEventHandler* eventHandler,
		[out]EventRegistrationToken* token);
	[id(0x60050001)]
	HRESULT __stdcall remove_DragStarting(
		[in]EventRegistrationToken token);
};
```
'!

!ICoreWebView2CompositionController5 categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2CompositionController5 methodsFor!

Add_DragStarting: eventHandler token: token
	"Private - Invoke the add_DragStarting() method of the COM object.

		HRESULT __stdcall add_DragStarting(
			[in]ICoreWebView2DragStartingEventHandler* eventHandler,
			[out]EventRegistrationToken* token);"

	<virtual stdcall: hresult 21 ICoreWebView2DragStartingEventHandler* sqword*>
	^self invalidCall: _failureCode!

Remove_DragStarting: token
	"Private - Invoke the remove_DragStarting() method of the COM object.

		HRESULT __stdcall remove_DragStarting(
			[in]EventRegistrationToken token);"

	<virtual stdcall: hresult 22 sqword>
	^self invalidCall: _failureCode! !

!ICoreWebView2CompositionController5 categoriesForMethods!
Add_DragStarting:token:!**auto generated**!COM Interfaces-ICoreWebView2CompositionController5!private! !
Remove_DragStarting:!**auto generated**!COM Interfaces-ICoreWebView2CompositionController5!private! !
!

!ICoreWebView2CompositionController5 class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2CompositionController5'
		ICoreWebView2CompositionController5 defineTemplate"

	self
		defineFunction: #Add_DragStarting:token:
			argumentTypes: 'ICoreWebView2DragStartingEventHandler* sqword*';
		defineFunction: #Remove_DragStarting:
			argumentTypes: 'sqword'
! !

!ICoreWebView2CompositionController5 class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

