"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2LaunchingExternalUriSchemeEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2LaunchingExternalUriSchemeEventHandler guid: ( IID fromString: '{74f712e0-8165-43a9-a13f-0cce597e75df}' )!

ICoreWebView2LaunchingExternalUriSchemeEventHandler comment: '`ICoreWebView2LaunchingExternalUriSchemeEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2LaunchingExternalUriSchemeEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(74f712e0-8165-43a9-a13f-0cce597e75df)
]
interface ICoreWebView2LaunchingExternalUriSchemeEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2* sender,
		[in]ICoreWebView2LaunchingExternalUriSchemeEventArgs* args);
};
```
'!

!ICoreWebView2LaunchingExternalUriSchemeEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2LaunchingExternalUriSchemeEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_LaunchingExternalUriScheme: self token: tokenBuffer!

basicUnregister
	source Remove_LaunchingExternalUriScheme: token! !

!ICoreWebView2LaunchingExternalUriSchemeEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2LaunchingExternalUriSchemeEventHandler class methodsFor!

argsClass
	^ICoreWebView2LaunchingExternalUriSchemeEventArgs!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2LaunchingExternalUriSchemeEventHandler'
		ICoreWebView2LaunchingExternalUriSchemeEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2* ICoreWebView2LaunchingExternalUriSchemeEventArgs*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#launchingExternalUriScheme:! !

!ICoreWebView2LaunchingExternalUriSchemeEventHandler class categoriesForMethods!
argsClass!constants!public! !
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

