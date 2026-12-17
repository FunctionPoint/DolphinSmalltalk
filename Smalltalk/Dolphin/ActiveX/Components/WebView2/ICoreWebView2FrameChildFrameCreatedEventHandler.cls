"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2FrameChildFrameCreatedEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2FrameChildFrameCreatedEventHandler guid: ( IID fromString: '{569e40e7-46b7-563d-83ae-1073155664d7}' )!

ICoreWebView2FrameChildFrameCreatedEventHandler comment: '`ICoreWebView2FrameChildFrameCreatedEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2FrameChildFrameCreatedEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(569e40e7-46b7-563d-83ae-1073155664d7)
]
interface ICoreWebView2FrameChildFrameCreatedEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2Frame* sender,
		[in]ICoreWebView2FrameCreatedEventArgs* args);
};
```
'!

!ICoreWebView2FrameChildFrameCreatedEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2FrameChildFrameCreatedEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_FrameCreated: self token: tokenBuffer!

basicUnregister
	source Remove_FrameCreated: token! !

!ICoreWebView2FrameChildFrameCreatedEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2FrameChildFrameCreatedEventHandler class methodsFor!

argsClass
	^ICoreWebView2FrameCreatedEventArgs!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2FrameChildFrameCreatedEventHandler'
		ICoreWebView2FrameChildFrameCreatedEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2Frame* ICoreWebView2FrameCreatedEventArgs*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#frameChildFrameCreated:! !

!ICoreWebView2FrameChildFrameCreatedEventHandler class categoriesForMethods!
argsClass!constants!public! !
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

