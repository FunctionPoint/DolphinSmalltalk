"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2NotificationCloseRequestedEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2NotificationCloseRequestedEventHandler guid: ( IID fromString: '{47c32d23-1e94-4733-85f1-d9bf4acd0974}' )!

ICoreWebView2NotificationCloseRequestedEventHandler comment: '`ICoreWebView2NotificationCloseRequestedEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2NotificationCloseRequestedEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(47c32d23-1e94-4733-85f1-d9bf4acd0974)
]
interface ICoreWebView2NotificationCloseRequestedEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2Notification* sender,
		[in]IUnknown* args);
};
```
'!

!ICoreWebView2NotificationCloseRequestedEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2NotificationCloseRequestedEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_CloseRequested: self token: tokenBuffer!

basicUnregister
	source Remove_CloseRequested: token! !

!ICoreWebView2NotificationCloseRequestedEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2NotificationCloseRequestedEventHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2NotificationCloseRequestedEventHandler'
		ICoreWebView2NotificationCloseRequestedEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2Notification* IUnknown*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#notificationCloseRequested! !

!ICoreWebView2NotificationCloseRequestedEventHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

