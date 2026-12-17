"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2ProcessExtendedInfo
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ProcessExtendedInfo guid: ( IID fromString: '{af4c4c2e-45db-11ee-be56-0242ac120002}' )!

ICoreWebView2ProcessExtendedInfo comment: '`ICoreWebView2ProcessExtendedInfo` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ProcessExtendedInfo'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(af4c4c2e-45db-11ee-be56-0242ac120002)
]
interface ICoreWebView2ProcessExtendedInfo : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall ProcessInfo(
		[out, retval]ICoreWebView2ProcessInfo** ProcessInfo);
	[id(0x60010001), propget]
	HRESULT __stdcall AssociatedFrameInfos(
		[out, retval]ICoreWebView2FrameInfoCollection** frames);
};
```
'!

!ICoreWebView2ProcessExtendedInfo categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ProcessExtendedInfo methodsFor!

get_AssociatedFrameInfos: frames
	"Private - Get the value of the 'AssociatedFrameInfos' property of the receiver.

		HRESULT __stdcall AssociatedFrameInfos(
			[out, retval]ICoreWebView2FrameInfoCollection** frames);"

	<virtual stdcall: hresult 5 ICoreWebView2FrameInfoCollection**>
	^self invalidCall: _failureCode!

get_ProcessInfo: processInfo
	"Private - Get the value of the 'ProcessInfo' property of the receiver.

		HRESULT __stdcall ProcessInfo(
			[out, retval]ICoreWebView2ProcessInfo** ProcessInfo);"

	<virtual stdcall: hresult 4 ICoreWebView2ProcessInfo**>
	^self invalidCall: _failureCode! !

!ICoreWebView2ProcessExtendedInfo categoriesForMethods!
get_AssociatedFrameInfos:!**auto generated**!COM Interfaces-ICoreWebView2ProcessExtendedInfo!private! !
get_ProcessInfo:!**auto generated**!COM Interfaces-ICoreWebView2ProcessExtendedInfo!private! !
!

!ICoreWebView2ProcessExtendedInfo class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ProcessExtendedInfo'
		ICoreWebView2ProcessExtendedInfo defineTemplate"

	self
		defineFunction: #get_ProcessInfo:
			argumentTypes: 'ICoreWebView2ProcessInfo**';
		defineFunction: #get_AssociatedFrameInfos:
			argumentTypes: 'ICoreWebView2FrameInfoCollection**'
! !

!ICoreWebView2ProcessExtendedInfo class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

