"Filed out from Dolphin Smalltalk"!

ICoreWebView2CompletedHandler subclass: #ICoreWebView2ExecuteScriptWithResultCompletedHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ExecuteScriptWithResultCompletedHandler guid: ( IID fromString: '{1bb5317b-8238-4c67-a7ff-baf6558f289d}' )!

ICoreWebView2ExecuteScriptWithResultCompletedHandler comment: '`ICoreWebView2ExecuteScriptWithResultCompletedHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ExecuteScriptWithResultCompletedHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(1bb5317b-8238-4c67-a7ff-baf6558f289d)
]
interface ICoreWebView2ExecuteScriptWithResultCompletedHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]HRESULT errorCode,
		[in]ICoreWebView2ExecuteScriptResult* result);
};
```
'!

!ICoreWebView2ExecuteScriptWithResultCompletedHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ExecuteScriptWithResultCompletedHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ExecuteScriptWithResultCompletedHandler'
		ICoreWebView2ExecuteScriptWithResultCompletedHandler defineTemplate"

	self
		defineFunction: #Invoke:arg:
			argumentTypes: 'hresult ICoreWebView2ExecuteScriptResult*'
! !

!ICoreWebView2ExecuteScriptWithResultCompletedHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

