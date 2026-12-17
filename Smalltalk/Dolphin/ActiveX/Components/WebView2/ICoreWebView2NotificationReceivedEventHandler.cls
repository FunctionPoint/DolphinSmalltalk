"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2NotificationReceivedEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2NotificationReceivedEventHandler guid: ( IID fromString: '{89c5d598-8788-423b-be97-e6e01c0f9ee3}' )!

ICoreWebView2NotificationReceivedEventHandler comment: '`ICoreWebView2NotificationReceivedEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2NotificationReceivedEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(89c5d598-8788-423b-be97-e6e01c0f9ee3)
]
interface ICoreWebView2NotificationReceivedEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2* sender,
		[in]ICoreWebView2NotificationReceivedEventArgs* args);
};
```
'!

!ICoreWebView2NotificationReceivedEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2NotificationReceivedEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_NotificationReceived: self token: tokenBuffer!

basicUnregister
	source Remove_NotificationReceived: token! !

!ICoreWebView2NotificationReceivedEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2NotificationReceivedEventHandler class methodsFor!

argsClass
	^ICoreWebView2NotificationReceivedEventArgs!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2NotificationReceivedEventHandler'
		ICoreWebView2NotificationReceivedEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2* ICoreWebView2NotificationReceivedEventArgs*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#notificationReceived:! !

!ICoreWebView2NotificationReceivedEventHandler class categoriesForMethods!
argsClass!constants!public! !
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

