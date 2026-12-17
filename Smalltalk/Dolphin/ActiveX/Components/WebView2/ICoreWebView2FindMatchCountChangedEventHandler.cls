"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2FindMatchCountChangedEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2FindMatchCountChangedEventHandler guid: ( IID fromString: '{da0d6827-4254-5b10-a6d9-412076afc9f3}' )!

ICoreWebView2FindMatchCountChangedEventHandler comment: '`ICoreWebView2FindMatchCountChangedEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2FindMatchCountChangedEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(da0d6827-4254-5b10-a6d9-412076afc9f3)
]
interface ICoreWebView2FindMatchCountChangedEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2Find* sender,
		[in]IUnknown* args);
};
```
'!

!ICoreWebView2FindMatchCountChangedEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2FindMatchCountChangedEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_MatchCountChanged: self token: tokenBuffer!

basicUnregister
	source Remove_MatchCountChanged: token! !

!ICoreWebView2FindMatchCountChangedEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2FindMatchCountChangedEventHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2FindMatchCountChangedEventHandler'
		ICoreWebView2FindMatchCountChangedEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2Find* IUnknown*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#findMatchCountChanged! !

!ICoreWebView2FindMatchCountChangedEventHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

