"Filed out from Dolphin Smalltalk"!

ICoreWebView2CompletedHandler subclass: #ICoreWebView2GetSharedWorkersCompletedHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2GetSharedWorkersCompletedHandler guid: ( IID fromString: '{1f3179ae-15e5-51e4-8583-be0caf85adc7}' )!

ICoreWebView2GetSharedWorkersCompletedHandler comment: '`ICoreWebView2GetSharedWorkersCompletedHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2GetSharedWorkersCompletedHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(1f3179ae-15e5-51e4-8583-be0caf85adc7)
]
interface ICoreWebView2GetSharedWorkersCompletedHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]HRESULT errorCode,
		[in]ICoreWebView2SharedWorkerCollectionView* result);
};
```
'!

!ICoreWebView2GetSharedWorkersCompletedHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2GetSharedWorkersCompletedHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2GetSharedWorkersCompletedHandler'
		ICoreWebView2GetSharedWorkersCompletedHandler defineTemplate"

	self
		defineFunction: #Invoke:arg:
			argumentTypes: 'hresult ICoreWebView2SharedWorkerCollectionView*'
! !

!ICoreWebView2GetSharedWorkersCompletedHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

