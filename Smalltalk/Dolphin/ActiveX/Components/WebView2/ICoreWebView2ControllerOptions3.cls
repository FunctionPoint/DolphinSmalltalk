"Filed out from Dolphin Smalltalk"!

ICoreWebView2ControllerOptions2 subclass: #ICoreWebView2ControllerOptions3
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ControllerOptions3 guid: ( IID fromString: '{b32b191a-8998-57ca-b7cb-e04617e4ce4a}' )!

ICoreWebView2ControllerOptions3 comment: '`ICoreWebView2ControllerOptions3` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ControllerOptions3'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(b32b191a-8998-57ca-b7cb-e04617e4ce4a)
]
interface ICoreWebView2ControllerOptions3 : ICoreWebView2ControllerOptions2
 {
	[id(0x60030000), propget]
	HRESULT __stdcall DefaultBackgroundColor(
		[out, retval]COREWEBVIEW2_COLOR* value);
	[id(0x60030000), propput]
	HRESULT __stdcall DefaultBackgroundColor(
		[in]COREWEBVIEW2_COLOR value);
};
```
'!

!ICoreWebView2ControllerOptions3 categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ControllerOptions3 methodsFor!

get_DefaultBackgroundColor: value
	"Private - Get the value of the 'DefaultBackgroundColor' property of the receiver.

		HRESULT __stdcall DefaultBackgroundColor(
			[out, retval]COREWEBVIEW2_COLOR* value);"

	<virtual stdcall: hresult 10 dword*>
	^self invalidCall: _failureCode!

put_DefaultBackgroundColor: value
	"Private - Set the value of the 'DefaultBackgroundColor' property of the object wrapped by the 
	 receiver to the <COREWEBVIEW2_COLOR> argument, value.

		HRESULT __stdcall DefaultBackgroundColor(
			[in]COREWEBVIEW2_COLOR value);"

	<virtual stdcall: hresult 11 dword>
	^self invalidCall: _failureCode! !

!ICoreWebView2ControllerOptions3 categoriesForMethods!
get_DefaultBackgroundColor:!**auto generated**!COM Interfaces-ICoreWebView2ControllerOptions3!private! !
put_DefaultBackgroundColor:!**auto generated**!COM Interfaces-ICoreWebView2ControllerOptions3!private! !
!

!ICoreWebView2ControllerOptions3 class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ControllerOptions3'
		ICoreWebView2ControllerOptions3 defineTemplate"

	self
		defineFunction: #get_DefaultBackgroundColor:
			argumentTypes: 'dword*';
		defineFunction: #put_DefaultBackgroundColor:
			argumentTypes: 'dword'
! !

!ICoreWebView2ControllerOptions3 class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

