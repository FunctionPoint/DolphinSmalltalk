"Filed out from Dolphin Smalltalk"!

ICoreWebView2AcceleratorKeyPressedEventArgs subclass: #ICoreWebView2AcceleratorKeyPressedEventArgs2
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2AcceleratorKeyPressedEventArgs2 guid: ( IID fromString: '{03b2c8c8-7799-4e34-bd66-ed26aa85f2bf}' )!

ICoreWebView2AcceleratorKeyPressedEventArgs2 comment: '`ICoreWebView2AcceleratorKeyPressedEventArgs2` is a wrapper class for the COM interface ''WebView2.ICoreWebView2AcceleratorKeyPressedEventArgs2'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(03b2c8c8-7799-4e34-bd66-ed26aa85f2bf)
]
interface ICoreWebView2AcceleratorKeyPressedEventArgs2 : ICoreWebView2AcceleratorKeyPressedEventArgs
 {
	[id(0x60020000), propget]
	HRESULT __stdcall IsBrowserAcceleratorKeyEnabled(
		[out, retval]long* value);
	[id(0x60020000), propput]
	HRESULT __stdcall IsBrowserAcceleratorKeyEnabled(
		[in]long value);
};
```
'!

!ICoreWebView2AcceleratorKeyPressedEventArgs2 categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2AcceleratorKeyPressedEventArgs2 methodsFor!

get_IsBrowserAcceleratorKeyEnabled: value
	"Private - Get the value of the 'IsBrowserAcceleratorKeyEnabled' property of the receiver.

		HRESULT __stdcall IsBrowserAcceleratorKeyEnabled(
			[out, retval]long* value);"

	<virtual stdcall: hresult 10 sdword*>
	^self invalidCall: _failureCode!

put_IsBrowserAcceleratorKeyEnabled: value
	"Private - Set the value of the 'IsBrowserAcceleratorKeyEnabled' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall IsBrowserAcceleratorKeyEnabled(
			[in]long value);"

	<virtual stdcall: hresult 11 sdword>
	^self invalidCall: _failureCode! !

!ICoreWebView2AcceleratorKeyPressedEventArgs2 categoriesForMethods!
get_IsBrowserAcceleratorKeyEnabled:!**auto generated**!COM Interfaces-ICoreWebView2AcceleratorKeyPressedEventArgs2!private! !
put_IsBrowserAcceleratorKeyEnabled:!**auto generated**!COM Interfaces-ICoreWebView2AcceleratorKeyPressedEventArgs2!private! !
!

!ICoreWebView2AcceleratorKeyPressedEventArgs2 class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2AcceleratorKeyPressedEventArgs2'
		ICoreWebView2AcceleratorKeyPressedEventArgs2 defineTemplate"

	self
		defineFunction: #get_IsBrowserAcceleratorKeyEnabled:
			argumentTypes: 'sdword*';
		defineFunction: #put_IsBrowserAcceleratorKeyEnabled:
			argumentTypes: 'sdword'
! !

!ICoreWebView2AcceleratorKeyPressedEventArgs2 class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

