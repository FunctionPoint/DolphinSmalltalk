"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventArgs subclass: #ICoreWebView2NonClientRegionChangedEventArgs
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2NonClientRegionChangedEventArgs guid: ( IID fromString: '{ab71d500-0820-4a52-809c-48db04ff93bf}' )!

ICoreWebView2NonClientRegionChangedEventArgs comment: '`ICoreWebView2NonClientRegionChangedEventArgs` is a wrapper class for the COM interface ''WebView2.ICoreWebView2NonClientRegionChangedEventArgs'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(ab71d500-0820-4a52-809c-48db04ff93bf)
]
interface ICoreWebView2NonClientRegionChangedEventArgs : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall RegionKind(
		[out, retval]COREWEBVIEW2_NON_CLIENT_REGION_KIND* value);
};
```
'!

!ICoreWebView2NonClientRegionChangedEventArgs categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2NonClientRegionChangedEventArgs methodsFor!

get_RegionKind: value
	"Private - Get the value of the 'RegionKind' property of the receiver.

		HRESULT __stdcall RegionKind(
			[out, retval]COREWEBVIEW2_NON_CLIENT_REGION_KIND* value);"

	<virtual stdcall: hresult 4 sdword*>
	^self invalidCall: _failureCode! !

!ICoreWebView2NonClientRegionChangedEventArgs categoriesForMethods!
get_RegionKind:!**auto generated**!COM Interfaces-ICoreWebView2NonClientRegionChangedEventArgs!private! !
!

!ICoreWebView2NonClientRegionChangedEventArgs class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2NonClientRegionChangedEventArgs'
		ICoreWebView2NonClientRegionChangedEventArgs defineTemplate"

	self
		defineFunction: #get_RegionKind:
			argumentTypes: 'sdword*'
! !

!ICoreWebView2NonClientRegionChangedEventArgs class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

