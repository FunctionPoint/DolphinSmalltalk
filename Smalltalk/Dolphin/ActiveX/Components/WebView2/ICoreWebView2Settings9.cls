"Filed out from Dolphin Smalltalk"!

ICoreWebView2Settings8 subclass: #ICoreWebView2Settings9
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2Settings9 guid: ( IID fromString: '{0528a73b-e92d-49f4-927a-e547dddaa37d}' )!

ICoreWebView2Settings9 comment: '`ICoreWebView2Settings9` is a wrapper class for the COM interface ''WebView2.ICoreWebView2Settings9'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(0528a73b-e92d-49f4-927a-e547dddaa37d)
]
interface ICoreWebView2Settings9 : ICoreWebView2Settings8
 {
	[id(0x60090000), propget]
	HRESULT __stdcall IsNonClientRegionSupportEnabled(
		[out, retval]long* value);
	[id(0x60090000), propput]
	HRESULT __stdcall IsNonClientRegionSupportEnabled(
		[in]long value);
};
```
'!

!ICoreWebView2Settings9 categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2Settings9 methodsFor!

get_IsNonClientRegionSupportEnabled: value
	"Private - Get the value of the 'IsNonClientRegionSupportEnabled' property of the receiver.

		HRESULT __stdcall IsNonClientRegionSupportEnabled(
			[out, retval]long* value);"

	<virtual stdcall: hresult 38 sdword*>
	^self invalidCall: _failureCode!

put_IsNonClientRegionSupportEnabled: value
	"Private - Set the value of the 'IsNonClientRegionSupportEnabled' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall IsNonClientRegionSupportEnabled(
			[in]long value);"

	<virtual stdcall: hresult 39 sdword>
	^self invalidCall: _failureCode! !

!ICoreWebView2Settings9 categoriesForMethods!
get_IsNonClientRegionSupportEnabled:!**auto generated**!COM Interfaces-ICoreWebView2Settings9!private! !
put_IsNonClientRegionSupportEnabled:!**auto generated**!COM Interfaces-ICoreWebView2Settings9!private! !
!

!ICoreWebView2Settings9 class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2Settings9'
		ICoreWebView2Settings9 defineTemplate"

	self
		defineFunction: #get_IsNonClientRegionSupportEnabled:
			argumentTypes: 'sdword*';
		defineFunction: #put_IsNonClientRegionSupportEnabled:
			argumentTypes: 'sdword'
! !

!ICoreWebView2Settings9 class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

