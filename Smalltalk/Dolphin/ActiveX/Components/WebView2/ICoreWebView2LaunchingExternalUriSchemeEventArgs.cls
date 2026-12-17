"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventArgs subclass: #ICoreWebView2LaunchingExternalUriSchemeEventArgs
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2LaunchingExternalUriSchemeEventArgs guid: ( IID fromString: '{07d1a6c3-7175-4ba1-9306-e593ca07e46c}' )!

ICoreWebView2LaunchingExternalUriSchemeEventArgs comment: '`ICoreWebView2LaunchingExternalUriSchemeEventArgs` is a wrapper class for the COM interface ''WebView2.ICoreWebView2LaunchingExternalUriSchemeEventArgs'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(07d1a6c3-7175-4ba1-9306-e593ca07e46c)
]
interface ICoreWebView2LaunchingExternalUriSchemeEventArgs : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall uri(
		[out, retval]LPWSTR* value);
	[id(0x60010001), propget]
	HRESULT __stdcall InitiatingOrigin(
		[out, retval]LPWSTR* value);
	[id(0x60010002), propget]
	HRESULT __stdcall IsUserInitiated(
		[out, retval]long* value);
	[id(0x60010003), propget]
	HRESULT __stdcall Cancel(
		[out, retval]long* value);
	[id(0x60010003), propput]
	HRESULT __stdcall Cancel(
		[in]long value);
	[id(0x60010005)]
	HRESULT __stdcall GetDeferral(
		[out, retval]ICoreWebView2Deferral** value);
};
```
'!

!ICoreWebView2LaunchingExternalUriSchemeEventArgs categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2LaunchingExternalUriSchemeEventArgs methodsFor!

get_Cancel: value
	"Private - Get the value of the 'Cancel' property of the receiver.

		HRESULT __stdcall Cancel(
			[out, retval]long* value);"

	<virtual stdcall: hresult 7 sdword*>
	^self invalidCall: _failureCode!

get_InitiatingOrigin: value
	"Private - Get the value of the 'InitiatingOrigin' property of the receiver.

		HRESULT __stdcall InitiatingOrigin(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 5 lpwstr*>
	^self invalidCall: _failureCode!

get_IsUserInitiated: value
	"Private - Get the value of the 'IsUserInitiated' property of the receiver.

		HRESULT __stdcall IsUserInitiated(
			[out, retval]long* value);"

	<virtual stdcall: hresult 6 sdword*>
	^self invalidCall: _failureCode!

get_uri: value
	"Private - Get the value of the 'uri' property of the receiver.

		HRESULT __stdcall uri(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 4 lpwstr*>
	^self invalidCall: _failureCode!

GetDeferral: value
	"Private - Invoke the GetDeferral() method of the COM object.

		HRESULT __stdcall GetDeferral(
			[out, retval]ICoreWebView2Deferral** value);"

	<virtual stdcall: hresult 9 ICoreWebView2Deferral**>
	^self invalidCall: _failureCode!

put_Cancel: value
	"Private - Set the value of the 'Cancel' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall Cancel(
			[in]long value);"

	<virtual stdcall: hresult 8 sdword>
	^self invalidCall: _failureCode! !

!ICoreWebView2LaunchingExternalUriSchemeEventArgs categoriesForMethods!
get_Cancel:!**auto generated**!COM Interfaces-ICoreWebView2LaunchingExternalUriSchemeEventArgs!private! !
get_InitiatingOrigin:!**auto generated**!COM Interfaces-ICoreWebView2LaunchingExternalUriSchemeEventArgs!private! !
get_IsUserInitiated:!**auto generated**!COM Interfaces-ICoreWebView2LaunchingExternalUriSchemeEventArgs!private! !
get_uri:!**auto generated**!COM Interfaces-ICoreWebView2LaunchingExternalUriSchemeEventArgs!private! !
GetDeferral:!**auto generated**!COM Interfaces-ICoreWebView2LaunchingExternalUriSchemeEventArgs!private! !
put_Cancel:!**auto generated**!COM Interfaces-ICoreWebView2LaunchingExternalUriSchemeEventArgs!private! !
!

!ICoreWebView2LaunchingExternalUriSchemeEventArgs class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2LaunchingExternalUriSchemeEventArgs'
		ICoreWebView2LaunchingExternalUriSchemeEventArgs defineTemplate"

	self
		defineFunction: #get_uri:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_InitiatingOrigin:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_IsUserInitiated:
			argumentTypes: 'sdword*';
		defineFunction: #get_Cancel:
			argumentTypes: 'sdword*';
		defineFunction: #put_Cancel:
			argumentTypes: 'sdword';
		defineFunction: #GetDeferral:
			argumentTypes: 'ICoreWebView2Deferral**'
! !

!ICoreWebView2LaunchingExternalUriSchemeEventArgs class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

