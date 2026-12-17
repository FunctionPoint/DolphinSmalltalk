"Filed out from Dolphin Smalltalk"!

ICoreWebView2Profile2 subclass: #ICoreWebView2Profile3
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2Profile3 guid: ( IID fromString: '{b188e659-5685-4e05-bdba-fc640e0f1992}' )!

ICoreWebView2Profile3 comment: '`ICoreWebView2Profile3` is a wrapper class for the COM interface ''WebView2.ICoreWebView2Profile3'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(b188e659-5685-4e05-bdba-fc640e0f1992)
]
interface ICoreWebView2Profile3 : ICoreWebView2Profile2
 {
	[id(0x60030000), propget]
	HRESULT __stdcall PreferredTrackingPreventionLevel(
		[out, retval]COREWEBVIEW2_TRACKING_PREVENTION_LEVEL* value);
	[id(0x60030000), propput]
	HRESULT __stdcall PreferredTrackingPreventionLevel(
		[in]COREWEBVIEW2_TRACKING_PREVENTION_LEVEL value);
};
```
'!

!ICoreWebView2Profile3 categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2Profile3 methodsFor!

get_PreferredTrackingPreventionLevel: value
	"Private - Get the value of the 'PreferredTrackingPreventionLevel' property of the receiver.

		HRESULT __stdcall PreferredTrackingPreventionLevel(
			[out, retval]COREWEBVIEW2_TRACKING_PREVENTION_LEVEL* value);"

	<virtual stdcall: hresult 14 sdword*>
	^self invalidCall: _failureCode!

put_PreferredTrackingPreventionLevel: value
	"Private - Set the value of the 'PreferredTrackingPreventionLevel' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall PreferredTrackingPreventionLevel(
			[in]COREWEBVIEW2_TRACKING_PREVENTION_LEVEL value);"

	<virtual stdcall: hresult 15 sdword>
	^self invalidCall: _failureCode! !

!ICoreWebView2Profile3 categoriesForMethods!
get_PreferredTrackingPreventionLevel:!**auto generated**!COM Interfaces-ICoreWebView2Profile3!private! !
put_PreferredTrackingPreventionLevel:!**auto generated**!COM Interfaces-ICoreWebView2Profile3!private! !
!

!ICoreWebView2Profile3 class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2Profile3'
		ICoreWebView2Profile3 defineTemplate"

	self
		defineFunction: #get_PreferredTrackingPreventionLevel:
			argumentTypes: 'sdword*';
		defineFunction: #put_PreferredTrackingPreventionLevel:
			argumentTypes: 'sdword'
! !

!ICoreWebView2Profile3 class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

