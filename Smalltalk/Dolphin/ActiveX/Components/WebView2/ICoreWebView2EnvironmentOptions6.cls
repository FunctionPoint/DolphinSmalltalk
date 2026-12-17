"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2EnvironmentOptions6
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2EnvironmentOptions6 guid: ( IID fromString: '{57d29cc3-c84f-42a0-b0e2-effbd5e179de}' )!

ICoreWebView2EnvironmentOptions6 comment: '`ICoreWebView2EnvironmentOptions6` is a wrapper class for the COM interface ''WebView2.ICoreWebView2EnvironmentOptions6'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(57d29cc3-c84f-42a0-b0e2-effbd5e179de)
]
interface ICoreWebView2EnvironmentOptions6 : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall AreBrowserExtensionsEnabled(
		[out, retval]long* value);
	[id(0x60010000), propput]
	HRESULT __stdcall AreBrowserExtensionsEnabled(
		[in]long value);
};
```
'!

!ICoreWebView2EnvironmentOptions6 categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2EnvironmentOptions6 methodsFor!

get_AreBrowserExtensionsEnabled: value
	"Private - Get the value of the 'AreBrowserExtensionsEnabled' property of the receiver.

		HRESULT __stdcall AreBrowserExtensionsEnabled(
			[out, retval]long* value);"

	<virtual stdcall: hresult 4 sdword*>
	^self invalidCall: _failureCode!

put_AreBrowserExtensionsEnabled: value
	"Private - Set the value of the 'AreBrowserExtensionsEnabled' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall AreBrowserExtensionsEnabled(
			[in]long value);"

	<virtual stdcall: hresult 5 sdword>
	^self invalidCall: _failureCode! !

!ICoreWebView2EnvironmentOptions6 categoriesForMethods!
get_AreBrowserExtensionsEnabled:!**auto generated**!COM Interfaces-ICoreWebView2EnvironmentOptions6!private! !
put_AreBrowserExtensionsEnabled:!**auto generated**!COM Interfaces-ICoreWebView2EnvironmentOptions6!private! !
!

!ICoreWebView2EnvironmentOptions6 class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2EnvironmentOptions6'
		ICoreWebView2EnvironmentOptions6 defineTemplate"

	self
		defineFunction: #get_AreBrowserExtensionsEnabled:
			argumentTypes: 'sdword*';
		defineFunction: #put_AreBrowserExtensionsEnabled:
			argumentTypes: 'sdword'
! !

!ICoreWebView2EnvironmentOptions6 class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

