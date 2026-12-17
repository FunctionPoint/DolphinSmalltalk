"Filed out from Dolphin Smalltalk"!

ICoreWebView2CompletedHandler subclass: #ICoreWebView2ProfileAddBrowserExtensionCompletedHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ProfileAddBrowserExtensionCompletedHandler guid: ( IID fromString: '{df1aab27-82b9-4ab6-aae8-017a49398c14}' )!

ICoreWebView2ProfileAddBrowserExtensionCompletedHandler comment: '`ICoreWebView2ProfileAddBrowserExtensionCompletedHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ProfileAddBrowserExtensionCompletedHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(df1aab27-82b9-4ab6-aae8-017a49398c14)
]
interface ICoreWebView2ProfileAddBrowserExtensionCompletedHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]HRESULT errorCode,
		[in]ICoreWebView2BrowserExtension* result);
};
```
'!

!ICoreWebView2ProfileAddBrowserExtensionCompletedHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ProfileAddBrowserExtensionCompletedHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ProfileAddBrowserExtensionCompletedHandler'
		ICoreWebView2ProfileAddBrowserExtensionCompletedHandler defineTemplate"

	self
		defineFunction: #Invoke:arg:
			argumentTypes: 'hresult ICoreWebView2BrowserExtension*'
! !

!ICoreWebView2ProfileAddBrowserExtensionCompletedHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

