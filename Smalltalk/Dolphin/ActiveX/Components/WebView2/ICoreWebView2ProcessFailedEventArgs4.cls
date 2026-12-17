"Filed out from Dolphin Smalltalk"!

ICoreWebView2ProcessFailedEventArgs3 subclass: #ICoreWebView2ProcessFailedEventArgs4
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ProcessFailedEventArgs4 guid: ( IID fromString: '{e00e3c7f-d6d3-5e64-b7ab-581b6316b227}' )!

ICoreWebView2ProcessFailedEventArgs4 comment: '`ICoreWebView2ProcessFailedEventArgs4` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ProcessFailedEventArgs4'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(e00e3c7f-d6d3-5e64-b7ab-581b6316b227)
]
interface ICoreWebView2ProcessFailedEventArgs4 : ICoreWebView2ProcessFailedEventArgs3
 {
	[id(0x60040000), propget]
	HRESULT __stdcall CrashReport(
		[out, retval]ICoreWebView2CrashReport** value);
};
```
'!

!ICoreWebView2ProcessFailedEventArgs4 categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ProcessFailedEventArgs4 methodsFor!

get_CrashReport: value
	"Private - Get the value of the 'CrashReport' property of the receiver.

		HRESULT __stdcall CrashReport(
			[out, retval]ICoreWebView2CrashReport** value);"

	<virtual stdcall: hresult 10 ICoreWebView2CrashReport**>
	^self invalidCall: _failureCode! !

!ICoreWebView2ProcessFailedEventArgs4 categoriesForMethods!
get_CrashReport:!**auto generated**!COM Interfaces-ICoreWebView2ProcessFailedEventArgs4!private! !
!

!ICoreWebView2ProcessFailedEventArgs4 class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ProcessFailedEventArgs4'
		ICoreWebView2ProcessFailedEventArgs4 defineTemplate"

	self
		defineFunction: #get_CrashReport:
			argumentTypes: 'ICoreWebView2CrashReport**'
! !

!ICoreWebView2ProcessFailedEventArgs4 class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

