"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventHandler subclass: #ICoreWebView2NonClientRegionChangedEventHandler
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2NonClientRegionChangedEventHandler guid: ( IID fromString: '{4a794e66-aa6c-46bd-93a3-382196837680}' )!

ICoreWebView2NonClientRegionChangedEventHandler comment: '`ICoreWebView2NonClientRegionChangedEventHandler` is a wrapper class for the COM interface ''WebView2.ICoreWebView2NonClientRegionChangedEventHandler'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(4a794e66-aa6c-46bd-93a3-382196837680)
]
interface ICoreWebView2NonClientRegionChangedEventHandler : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall Invoke(
		[in]ICoreWebView2CompositionController* sender,
		[in]ICoreWebView2NonClientRegionChangedEventArgs* args);
};
```
'!

!ICoreWebView2NonClientRegionChangedEventHandler categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2NonClientRegionChangedEventHandler methodsFor!

basicRegister: tokenBuffer
	source Add_NonClientRegionChanged: self token: tokenBuffer!

basicUnregister
	source Remove_NonClientRegionChanged: token! !

!ICoreWebView2NonClientRegionChangedEventHandler categoriesForMethods!
basicRegister:!private!realizing/unrealizing! !
basicUnregister!private!realizing/unrealizing! !
!

!ICoreWebView2NonClientRegionChangedEventHandler class methodsFor!

argsClass
	^ICoreWebView2NonClientRegionChangedEventArgs!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2NonClientRegionChangedEventHandler'
		ICoreWebView2NonClientRegionChangedEventHandler defineTemplate"

	self
		defineFunction: #Invoke:args:
			argumentTypes: 'ICoreWebView2CompositionController* ICoreWebView2NonClientRegionChangedEventArgs*'!

eventName
	"Answer the symbolic name for this event (i.e. the SASE event trigger name)"

	^#nonClientRegionChanged:! !

!ICoreWebView2NonClientRegionChangedEventHandler class categoriesForMethods!
argsClass!constants!public! !
defineFunctions!**auto generated**!initializing!public! !
eventName!constants!public! !
!

