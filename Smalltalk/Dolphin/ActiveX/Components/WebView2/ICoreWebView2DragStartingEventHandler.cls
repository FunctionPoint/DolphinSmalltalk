"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2DragStartingEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2DragStartingEventHandler guid: ( IID fromString: '{3b149321-83c3-5d1f-b03f-a42899bc1c15}' )!

ICoreWebView2DragStartingEventHandler comment: '`ICoreWebView2DragStartingEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2DragStartingEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(3b149321-83c3-5d1f-b03f-a42899bc1c15)
]
interface ICoreWebView2DragStartingEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2CompositionController* sender,
		[in]ICoreWebView2DragStartingEventArgs* args);
};
```
'!

!ICoreWebView2DragStartingEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2DragStartingEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_DragStarting: self token: tokenBuffer!

basicUnregister
	source Remove_DragStarting: token! !

!ICoreWebView2DragStartingEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2DragStartingEventHandler class methodsFor!

argsClass
	^ICoreWebView2DragStartingEventArgs!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2DragStartingEventHandler'
		ICoreWebView2DragStartingEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2CompositionController* ICoreWebView2DragStartingEventArgs*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#dragStarting:! !

!ICoreWebView2DragStartingEventHandler class categoriesForMethods!
argsClass!constants!public! !
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

