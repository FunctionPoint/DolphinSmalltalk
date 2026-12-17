"Filed out from Dolphin Smalltalk"!

ICoreWebView2CompletedHandler subclass: #ICoreWebView2GetNonDefaultPermissionSettingsCompletedHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2GetNonDefaultPermissionSettingsCompletedHandler guid: ( IID fromString: '{38274481-a15c-4563-94cf-990edc9aeb95}' )!

ICoreWebView2GetNonDefaultPermissionSettingsCompletedHandler comment: '`ICoreWebView2GetNonDefaultPermissionSettingsCompletedHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2GetNonDefaultPermissionSettingsCompletedHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(38274481-a15c-4563-94cf-990edc9aeb95)
]
interface ICoreWebView2GetNonDefaultPermissionSettingsCompletedHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]HRESULT errorCode,
		[in]ICoreWebView2PermissionSettingCollectionView* result);
};
```
'!

!ICoreWebView2GetNonDefaultPermissionSettingsCompletedHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2GetNonDefaultPermissionSettingsCompletedHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2GetNonDefaultPermissionSettingsCompletedHandler'
		ICoreWebView2GetNonDefaultPermissionSettingsCompletedHandler defineTemplate"

	self
		defineFunction: #Invoke:arg:
			argumentTypes: 'hresult ICoreWebView2PermissionSettingCollectionView*'
! !

!ICoreWebView2GetNonDefaultPermissionSettingsCompletedHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

