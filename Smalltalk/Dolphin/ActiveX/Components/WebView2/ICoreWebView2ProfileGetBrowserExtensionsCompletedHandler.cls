"Filed out from Dolphin Smalltalk"!

ICoreWebView2CompletedHandler subclass: #ICoreWebView2ProfileGetBrowserExtensionsCompletedHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ProfileGetBrowserExtensionsCompletedHandler guid: ( IID fromString: '{fce16a1c-f107-4601-8b75-fc4940ae25d0}' )!

ICoreWebView2ProfileGetBrowserExtensionsCompletedHandler comment: '`ICoreWebView2ProfileGetBrowserExtensionsCompletedHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ProfileGetBrowserExtensionsCompletedHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(fce16a1c-f107-4601-8b75-fc4940ae25d0)
]
interface ICoreWebView2ProfileGetBrowserExtensionsCompletedHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]HRESULT errorCode,
		[in]ICoreWebView2BrowserExtensionList* result);
};
```
'!

!ICoreWebView2ProfileGetBrowserExtensionsCompletedHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ProfileGetBrowserExtensionsCompletedHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ProfileGetBrowserExtensionsCompletedHandler'
		ICoreWebView2ProfileGetBrowserExtensionsCompletedHandler defineTemplate"

	self
		defineFunction: #Invoke:arg:
			argumentTypes: 'hresult ICoreWebView2BrowserExtensionList*'
! !

!ICoreWebView2ProfileGetBrowserExtensionsCompletedHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

