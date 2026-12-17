"Filed out from Dolphin Smalltalk"!

ICoreWebView2CompletedHandler subclass: #ICoreWebView2FindStartCompletedHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2FindStartCompletedHandler guid: ( IID fromString: '{6a90ecaf-44b0-5bd9-8f07-1967e17be9fb}' )!

ICoreWebView2FindStartCompletedHandler comment: '`ICoreWebView2FindStartCompletedHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2FindStartCompletedHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(6a90ecaf-44b0-5bd9-8f07-1967e17be9fb)
]
interface ICoreWebView2FindStartCompletedHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]HRESULT errorCode);
};
```
'!

!ICoreWebView2FindStartCompletedHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2FindStartCompletedHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2FindStartCompletedHandler'
		ICoreWebView2FindStartCompletedHandler defineTemplate"

	self
		defineFunction: #Invoke:
			argumentTypes: 'hresult'
! !

!ICoreWebView2FindStartCompletedHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

