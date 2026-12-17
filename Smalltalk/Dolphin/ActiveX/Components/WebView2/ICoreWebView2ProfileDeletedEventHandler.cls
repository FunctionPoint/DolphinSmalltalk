"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2ProfileDeletedEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ProfileDeletedEventHandler guid: ( IID fromString: '{df35055d-772e-4dbe-b743-5fbf74a2b258}' )!

ICoreWebView2ProfileDeletedEventHandler comment: '`ICoreWebView2ProfileDeletedEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ProfileDeletedEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(df35055d-772e-4dbe-b743-5fbf74a2b258)
]
interface ICoreWebView2ProfileDeletedEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2Profile* sender,
		[in]IUnknown* args);
};
```
'!

!ICoreWebView2ProfileDeletedEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ProfileDeletedEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_Deleted: self token: tokenBuffer!

basicUnregister
	source Remove_Deleted: token! !

!ICoreWebView2ProfileDeletedEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2ProfileDeletedEventHandler class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ProfileDeletedEventHandler'
		ICoreWebView2ProfileDeletedEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2Profile* IUnknown*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#profileDeleted! !

!ICoreWebView2ProfileDeletedEventHandler class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

