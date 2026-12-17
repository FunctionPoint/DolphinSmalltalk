"Filed out from Dolphin Smalltalk"!

ICoreWebView2CompletedHandler subclass: #ICoreWebView2ShowSaveAsUICompletedHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ShowSaveAsUICompletedHandler guid: ( IID fromString: '{e24b07e3-8169-5c34-994a-7f6478946a3c}' )!

ICoreWebView2ShowSaveAsUICompletedHandler comment: '`ICoreWebView2ShowSaveAsUICompletedHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ShowSaveAsUICompletedHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(e24b07e3-8169-5c34-994a-7f6478946a3c)
]
interface ICoreWebView2ShowSaveAsUICompletedHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]HRESULT errorCode,
		[in]COREWEBVIEW2_SAVE_AS_UI_RESULT result);
};
```
'!

!ICoreWebView2ShowSaveAsUICompletedHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ShowSaveAsUICompletedHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ShowSaveAsUICompletedHandler'
		ICoreWebView2ShowSaveAsUICompletedHandler defineTemplate"

	self
		defineFunction: #Invoke:arg:
			argumentTypes: 'hresult sdword'
! !

!ICoreWebView2ShowSaveAsUICompletedHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

