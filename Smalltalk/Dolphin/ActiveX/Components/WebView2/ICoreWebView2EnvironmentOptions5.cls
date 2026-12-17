"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2EnvironmentOptions5
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2EnvironmentOptions5 guid: ( IID fromString: '{0ae35d64-c47f-4464-814e-259c345d1501}' )!

ICoreWebView2EnvironmentOptions5 comment: '`ICoreWebView2EnvironmentOptions5` is a wrapper class for the COM interface ''WebView2.ICoreWebView2EnvironmentOptions5'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(0ae35d64-c47f-4464-814e-259c345d1501)
]
interface ICoreWebView2EnvironmentOptions5 : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall EnableTrackingPrevention(
		[out, retval]long* value);
	[id(0x60010000), propput]
	HRESULT __stdcall EnableTrackingPrevention(
		[in]long value);
};
```
'!

!ICoreWebView2EnvironmentOptions5 categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2EnvironmentOptions5 methodsFor!

get_EnableTrackingPrevention: value
	"Private - Get the value of the 'EnableTrackingPrevention' property of the receiver.

		HRESULT __stdcall EnableTrackingPrevention(
			[out, retval]long* value);"

	<virtual stdcall: hresult 4 sdword*>
	^self invalidCall: _failureCode!

put_EnableTrackingPrevention: value
	"Private - Set the value of the 'EnableTrackingPrevention' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall EnableTrackingPrevention(
			[in]long value);"

	<virtual stdcall: hresult 5 sdword>
	^self invalidCall: _failureCode! !

!ICoreWebView2EnvironmentOptions5 categoriesForMethods!
get_EnableTrackingPrevention:!**auto generated**!COM Interfaces-ICoreWebView2EnvironmentOptions5!private! !
put_EnableTrackingPrevention:!**auto generated**!COM Interfaces-ICoreWebView2EnvironmentOptions5!private! !
!

!ICoreWebView2EnvironmentOptions5 class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2EnvironmentOptions5'
		ICoreWebView2EnvironmentOptions5 defineTemplate"

	self
		defineFunction: #get_EnableTrackingPrevention:
			argumentTypes: 'sdword*';
		defineFunction: #put_EnableTrackingPrevention:
			argumentTypes: 'sdword'
! !

!ICoreWebView2EnvironmentOptions5 class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

