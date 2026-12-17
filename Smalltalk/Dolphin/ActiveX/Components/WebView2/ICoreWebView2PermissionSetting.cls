"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2PermissionSetting
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2PermissionSetting guid: ( IID fromString: '{792b6eca-5576-421c-9119-74ebb3a4ffb3}' )!

ICoreWebView2PermissionSetting comment: '`ICoreWebView2PermissionSetting` is a wrapper class for the COM interface ''WebView2.ICoreWebView2PermissionSetting'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(792b6eca-5576-421c-9119-74ebb3a4ffb3)
]
interface ICoreWebView2PermissionSetting : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall PermissionKind(
		[out, retval]COREWEBVIEW2_PERMISSION_KIND* value);
	[id(0x60010001), propget]
	HRESULT __stdcall PermissionOrigin(
		[out, retval]LPWSTR* value);
	[id(0x60010002), propget]
	HRESULT __stdcall PermissionState(
		[out, retval]COREWEBVIEW2_PERMISSION_STATE* value);
};
```
'!

!ICoreWebView2PermissionSetting categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2PermissionSetting methodsFor!

get_PermissionKind: value
	"Private - Get the value of the 'PermissionKind' property of the receiver.

		HRESULT __stdcall PermissionKind(
			[out, retval]COREWEBVIEW2_PERMISSION_KIND* value);"

	<virtual stdcall: hresult 4 sdword*>
	^self invalidCall: _failureCode!

get_PermissionOrigin: value
	"Private - Get the value of the 'PermissionOrigin' property of the receiver.

		HRESULT __stdcall PermissionOrigin(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 5 lpwstr*>
	^self invalidCall: _failureCode!

get_PermissionState: value
	"Private - Get the value of the 'PermissionState' property of the receiver.

		HRESULT __stdcall PermissionState(
			[out, retval]COREWEBVIEW2_PERMISSION_STATE* value);"

	<virtual stdcall: hresult 6 sdword*>
	^self invalidCall: _failureCode! !

!ICoreWebView2PermissionSetting categoriesForMethods!
get_PermissionKind:!**auto generated**!COM Interfaces-ICoreWebView2PermissionSetting!private! !
get_PermissionOrigin:!**auto generated**!COM Interfaces-ICoreWebView2PermissionSetting!private! !
get_PermissionState:!**auto generated**!COM Interfaces-ICoreWebView2PermissionSetting!private! !
!

!ICoreWebView2PermissionSetting class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2PermissionSetting'
		ICoreWebView2PermissionSetting defineTemplate"

	self
		defineFunction: #get_PermissionKind:
			argumentTypes: 'sdword*';
		defineFunction: #get_PermissionOrigin:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_PermissionState:
			argumentTypes: 'sdword*'
! !

!ICoreWebView2PermissionSetting class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

