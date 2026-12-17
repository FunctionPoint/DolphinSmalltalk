"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventArgs subclass: #ICoreWebView2ScreenCaptureStartingEventArgs
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ScreenCaptureStartingEventArgs guid: ( IID fromString: '{892c03fd-aee3-5eba-a1fa-6fd2f6484b2b}' )!

ICoreWebView2ScreenCaptureStartingEventArgs comment: '`ICoreWebView2ScreenCaptureStartingEventArgs` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ScreenCaptureStartingEventArgs'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(892c03fd-aee3-5eba-a1fa-6fd2f6484b2b)
]
interface ICoreWebView2ScreenCaptureStartingEventArgs : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall Cancel(
		[out, retval]long* value);
	[id(0x60010000), propput]
	HRESULT __stdcall Cancel(
		[in]long value);
	[id(0x60010002), propget]
	HRESULT __stdcall Handled(
		[out, retval]long* value);
	[id(0x60010002), propput]
	HRESULT __stdcall Handled(
		[in]long value);
	[id(0x60010004), propget]
	HRESULT __stdcall OriginalSourceFrameInfo(
		[out, retval]ICoreWebView2FrameInfo** value);
	[id(0x60010005)]
	HRESULT __stdcall GetDeferral(
		[out, retval]ICoreWebView2Deferral** value);
};
```
'!

!ICoreWebView2ScreenCaptureStartingEventArgs categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ScreenCaptureStartingEventArgs methodsFor!

get_Cancel: value
	"Private - Get the value of the 'Cancel' property of the receiver.

		HRESULT __stdcall Cancel(
			[out, retval]long* value);"

	<virtual stdcall: hresult 4 sdword*>
	^self invalidCall: _failureCode!

get_Handled: value
	"Private - Get the value of the 'Handled' property of the receiver.

		HRESULT __stdcall Handled(
			[out, retval]long* value);"

	<virtual stdcall: hresult 6 sdword*>
	^self invalidCall: _failureCode!

get_OriginalSourceFrameInfo: value
	"Private - Get the value of the 'OriginalSourceFrameInfo' property of the receiver.

		HRESULT __stdcall OriginalSourceFrameInfo(
			[out, retval]ICoreWebView2FrameInfo** value);"

	<virtual stdcall: hresult 8 ICoreWebView2FrameInfo**>
	^self invalidCall: _failureCode!

GetDeferral: value
	"Private - Invoke the GetDeferral() method of the COM object.

		HRESULT __stdcall GetDeferral(
			[out, retval]ICoreWebView2Deferral** value);"

	<virtual stdcall: hresult 9 ICoreWebView2Deferral**>
	^self invalidCall: _failureCode!

put_Cancel: value
	"Private - Set the value of the 'Cancel' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall Cancel(
			[in]long value);"

	<virtual stdcall: hresult 5 sdword>
	^self invalidCall: _failureCode!

put_Handled: value
	"Private - Set the value of the 'Handled' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall Handled(
			[in]long value);"

	<virtual stdcall: hresult 7 sdword>
	^self invalidCall: _failureCode! !

!ICoreWebView2ScreenCaptureStartingEventArgs categoriesForMethods!
get_Cancel:!**auto generated**!COM Interfaces-ICoreWebView2ScreenCaptureStartingEventArgs!private! !
get_Handled:!**auto generated**!COM Interfaces-ICoreWebView2ScreenCaptureStartingEventArgs!private! !
get_OriginalSourceFrameInfo:!**auto generated**!COM Interfaces-ICoreWebView2ScreenCaptureStartingEventArgs!private! !
GetDeferral:!**auto generated**!COM Interfaces-ICoreWebView2ScreenCaptureStartingEventArgs!private! !
put_Cancel:!**auto generated**!COM Interfaces-ICoreWebView2ScreenCaptureStartingEventArgs!private! !
put_Handled:!**auto generated**!COM Interfaces-ICoreWebView2ScreenCaptureStartingEventArgs!private! !
!

!ICoreWebView2ScreenCaptureStartingEventArgs class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ScreenCaptureStartingEventArgs'
		ICoreWebView2ScreenCaptureStartingEventArgs defineTemplate"

	self
		defineFunction: #get_Cancel:
			argumentTypes: 'sdword*';
		defineFunction: #put_Cancel:
			argumentTypes: 'sdword';
		defineFunction: #get_Handled:
			argumentTypes: 'sdword*';
		defineFunction: #put_Handled:
			argumentTypes: 'sdword';
		defineFunction: #get_OriginalSourceFrameInfo:
			argumentTypes: 'ICoreWebView2FrameInfo**';
		defineFunction: #GetDeferral:
			argumentTypes: 'ICoreWebView2Deferral**'
! !

!ICoreWebView2ScreenCaptureStartingEventArgs class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

