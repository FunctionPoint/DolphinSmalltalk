"Filed out from Dolphin Smalltalk"!

ICoreWebView2_18 subclass: #ICoreWebView2_19
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2_19 guid: ( IID fromString: '{6921f954-79b0-437f-a997-c85811897c68}' )!

ICoreWebView2_19 comment: '`ICoreWebView2_19` is a wrapper class for the COM interface ''WebView2.ICoreWebView2_19'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(6921f954-79b0-437f-a997-c85811897c68)
]
interface ICoreWebView2_19 : ICoreWebView2_18
 {
	[id(0x60130000), propget]
	HRESULT __stdcall MemoryUsageTargetLevel(
		[out, retval]COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL* value);
	[id(0x60130000), propput]
	HRESULT __stdcall MemoryUsageTargetLevel(
		[in]COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL value);
};
```
'!

!ICoreWebView2_19 categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2_19 methodsFor!

get_MemoryUsageTargetLevel: value
	"Private - Get the value of the 'MemoryUsageTargetLevel' property of the receiver.

		HRESULT __stdcall MemoryUsageTargetLevel(
			[out, retval]COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL* value);"

	<virtual stdcall: hresult 120 sdword*>
	^self invalidCall: _failureCode!

put_MemoryUsageTargetLevel: value
	"Private - Set the value of the 'MemoryUsageTargetLevel' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall MemoryUsageTargetLevel(
			[in]COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL value);"

	<virtual stdcall: hresult 121 sdword>
	^self invalidCall: _failureCode! !

!ICoreWebView2_19 categoriesForMethods!
get_MemoryUsageTargetLevel:!**auto generated**!COM Interfaces-ICoreWebView2_19!private! !
put_MemoryUsageTargetLevel:!**auto generated**!COM Interfaces-ICoreWebView2_19!private! !
!

!ICoreWebView2_19 class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2_19'
		ICoreWebView2_19 defineTemplate"

	self
		defineFunction: #get_MemoryUsageTargetLevel:
			argumentTypes: 'sdword*';
		defineFunction: #put_MemoryUsageTargetLevel:
			argumentTypes: 'sdword'
! !

!ICoreWebView2_19 class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

