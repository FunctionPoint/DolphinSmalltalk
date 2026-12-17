"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2FindActiveMatchIndexChangedEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2FindActiveMatchIndexChangedEventHandler guid: ( IID fromString: '{0054f514-9a8e-5876-aed5-30b37f8c86a5}' )!

ICoreWebView2FindActiveMatchIndexChangedEventHandler comment: '`ICoreWebView2FindActiveMatchIndexChangedEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2FindActiveMatchIndexChangedEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(0054f514-9a8e-5876-aed5-30b37f8c86a5)
]
interface ICoreWebView2FindActiveMatchIndexChangedEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2Find* sender,
		[in]IUnknown* args);
};
```
'!

!ICoreWebView2FindActiveMatchIndexChangedEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2FindActiveMatchIndexChangedEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_ActiveMatchIndexChanged: self token: tokenBuffer!

basicUnregister
	source Remove_ActiveMatchIndexChanged: token! !

!ICoreWebView2FindActiveMatchIndexChangedEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2FindActiveMatchIndexChangedEventHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2FindActiveMatchIndexChangedEventHandler'
		ICoreWebView2FindActiveMatchIndexChangedEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2Find* IUnknown*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#findActiveMatchIndexChanged! !

!ICoreWebView2FindActiveMatchIndexChangedEventHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

