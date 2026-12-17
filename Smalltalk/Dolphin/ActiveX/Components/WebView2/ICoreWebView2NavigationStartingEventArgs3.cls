"Filed out from Dolphin Smalltalk"!

ICoreWebView2NavigationStartingEventArgs2 subclass: #ICoreWebView2NavigationStartingEventArgs3
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2NavigationStartingEventArgs3 guid: ( IID fromString: '{ddffe494-4942-4bd2-ab73-35b8ff40e19f}' )!

ICoreWebView2NavigationStartingEventArgs3 comment: '`ICoreWebView2NavigationStartingEventArgs3` is a wrapper class for the COM interface ''WebView2.ICoreWebView2NavigationStartingEventArgs3'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(ddffe494-4942-4bd2-ab73-35b8ff40e19f)
]
interface ICoreWebView2NavigationStartingEventArgs3 : ICoreWebView2NavigationStartingEventArgs2
 {
	[id(0x60030000), propget]
	HRESULT __stdcall NavigationKind(
		[out, retval]COREWEBVIEW2_NAVIGATION_KIND* value);
};
```
'!

!ICoreWebView2NavigationStartingEventArgs3 categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2NavigationStartingEventArgs3 methodsFor!

get_NavigationKind: value
	"Private - Get the value of the 'NavigationKind' property of the receiver.

		HRESULT __stdcall NavigationKind(
			[out, retval]COREWEBVIEW2_NAVIGATION_KIND* value);"

	<virtual stdcall: hresult 13 sdword*>
	^self invalidCall: _failureCode! !

!ICoreWebView2NavigationStartingEventArgs3 categoriesForMethods!
get_NavigationKind:!**auto generated**!COM Interfaces-ICoreWebView2NavigationStartingEventArgs3!private! !
!

!ICoreWebView2NavigationStartingEventArgs3 class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2NavigationStartingEventArgs3'
		ICoreWebView2NavigationStartingEventArgs3 defineTemplate"

	self
		defineFunction: #get_NavigationKind:
			argumentTypes: 'sdword*'
! !

!ICoreWebView2NavigationStartingEventArgs3 class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

