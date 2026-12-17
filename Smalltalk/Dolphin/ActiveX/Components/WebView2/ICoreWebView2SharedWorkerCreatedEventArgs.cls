"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventArgs subclass: #ICoreWebView2SharedWorkerCreatedEventArgs
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2SharedWorkerCreatedEventArgs guid: ( IID fromString: '{9f6615b0-08f1-5baa-9c95-a02a1dc56d3f}' )!

ICoreWebView2SharedWorkerCreatedEventArgs comment: '`ICoreWebView2SharedWorkerCreatedEventArgs` is a wrapper class for the COM interface ''WebView2.ICoreWebView2SharedWorkerCreatedEventArgs'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(9f6615b0-08f1-5baa-9c95-a02a1dc56d3f)
]
interface ICoreWebView2SharedWorkerCreatedEventArgs : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall Worker(
		[out, retval]ICoreWebView2SharedWorker** value);
};
```
'!

!ICoreWebView2SharedWorkerCreatedEventArgs categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2SharedWorkerCreatedEventArgs methodsFor!

get_Worker: value
	"Private - Get the value of the 'Worker' property of the receiver.

		HRESULT __stdcall Worker(
			[out, retval]ICoreWebView2SharedWorker** value);"

	<virtual stdcall: hresult 4 ICoreWebView2SharedWorker**>
	^self invalidCall: _failureCode! !

!ICoreWebView2SharedWorkerCreatedEventArgs categoriesForMethods!
get_Worker:!**auto generated**!COM Interfaces-ICoreWebView2SharedWorkerCreatedEventArgs!private! !
!

!ICoreWebView2SharedWorkerCreatedEventArgs class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2SharedWorkerCreatedEventArgs'
		ICoreWebView2SharedWorkerCreatedEventArgs defineTemplate"

	self
		defineFunction: #get_Worker:
			argumentTypes: 'ICoreWebView2SharedWorker**'
! !

!ICoreWebView2SharedWorkerCreatedEventArgs class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

