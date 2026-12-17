"Filed out from Dolphin Smalltalk"!

ICoreWebView2CompletedHandler subclass: #ICoreWebView2BrowserExtensionRemoveCompletedHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2BrowserExtensionRemoveCompletedHandler guid: ( IID fromString: '{8e41909a-9b18-4bb1-8cdf-930f467a50be}' )!

ICoreWebView2BrowserExtensionRemoveCompletedHandler comment: '`ICoreWebView2BrowserExtensionRemoveCompletedHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2BrowserExtensionRemoveCompletedHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(8e41909a-9b18-4bb1-8cdf-930f467a50be)
]
interface ICoreWebView2BrowserExtensionRemoveCompletedHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]HRESULT errorCode);
};
```
'!

!ICoreWebView2BrowserExtensionRemoveCompletedHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2BrowserExtensionRemoveCompletedHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2BrowserExtensionRemoveCompletedHandler'
		ICoreWebView2BrowserExtensionRemoveCompletedHandler defineTemplate"

	self
		defineFunction: #Invoke:
			argumentTypes: 'hresult'
! !

!ICoreWebView2BrowserExtensionRemoveCompletedHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

