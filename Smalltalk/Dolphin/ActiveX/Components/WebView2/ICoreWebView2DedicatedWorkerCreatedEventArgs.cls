"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventArgs subclass: #ICoreWebView2DedicatedWorkerCreatedEventArgs
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2DedicatedWorkerCreatedEventArgs guid: ( IID fromString: '{910c52af-8129-516d-ab9a-b524e377d8ac}' )!

ICoreWebView2DedicatedWorkerCreatedEventArgs comment: '`ICoreWebView2DedicatedWorkerCreatedEventArgs` is a wrapper class for the COM interface ''WebView2.ICoreWebView2DedicatedWorkerCreatedEventArgs'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(910c52af-8129-516d-ab9a-b524e377d8ac)
]
interface ICoreWebView2DedicatedWorkerCreatedEventArgs : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall OriginalSourceFrameInfo(
		[out, retval]ICoreWebView2FrameInfo** value);
	[id(0x60010001), propget]
	HRESULT __stdcall Worker(
		[out, retval]ICoreWebView2DedicatedWorker** value);
};
```
'!

!ICoreWebView2DedicatedWorkerCreatedEventArgs categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2DedicatedWorkerCreatedEventArgs methodsFor!

get_OriginalSourceFrameInfo: value
	"Private - Get the value of the 'OriginalSourceFrameInfo' property of the receiver.

		HRESULT __stdcall OriginalSourceFrameInfo(
			[out, retval]ICoreWebView2FrameInfo** value);"

	<virtual stdcall: hresult 4 ICoreWebView2FrameInfo**>
	^self invalidCall: _failureCode!

get_Worker: value
	"Private - Get the value of the 'Worker' property of the receiver.

		HRESULT __stdcall Worker(
			[out, retval]ICoreWebView2DedicatedWorker** value);"

	<virtual stdcall: hresult 5 ICoreWebView2DedicatedWorker**>
	^self invalidCall: _failureCode! !

!ICoreWebView2DedicatedWorkerCreatedEventArgs categoriesForMethods!
get_OriginalSourceFrameInfo:!**auto generated**!COM Interfaces-ICoreWebView2DedicatedWorkerCreatedEventArgs!private! !
get_Worker:!**auto generated**!COM Interfaces-ICoreWebView2DedicatedWorkerCreatedEventArgs!private! !
!

!ICoreWebView2DedicatedWorkerCreatedEventArgs class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2DedicatedWorkerCreatedEventArgs'
		ICoreWebView2DedicatedWorkerCreatedEventArgs defineTemplate"

	self
		defineFunction: #get_OriginalSourceFrameInfo:
			argumentTypes: 'ICoreWebView2FrameInfo**';
		defineFunction: #get_Worker:
			argumentTypes: 'ICoreWebView2DedicatedWorker**'
! !

!ICoreWebView2DedicatedWorkerCreatedEventArgs class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

