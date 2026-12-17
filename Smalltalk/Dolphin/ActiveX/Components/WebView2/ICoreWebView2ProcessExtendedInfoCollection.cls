"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2ProcessExtendedInfoCollection
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ProcessExtendedInfoCollection guid: ( IID fromString: '{32efa696-407a-11ee-be56-0242ac120002}' )!

ICoreWebView2ProcessExtendedInfoCollection comment: '`ICoreWebView2ProcessExtendedInfoCollection` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ProcessExtendedInfoCollection'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(32efa696-407a-11ee-be56-0242ac120002)
]
interface ICoreWebView2ProcessExtendedInfoCollection : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall Count(
		[out, retval]unsigned int* value);
	[id(0x60010001)]
	HRESULT __stdcall GetValueAtIndex(
		[in]unsigned int index,
		[out, retval]ICoreWebView2ProcessExtendedInfo** value);
};
```
'!

!ICoreWebView2ProcessExtendedInfoCollection categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ProcessExtendedInfoCollection methodsFor!

get_Count: value
	"Private - Get the value of the 'Count' property of the receiver.

		HRESULT __stdcall Count(
			[out, retval]unsigned int* value);"

	<virtual stdcall: hresult 4 dword*>
	^self invalidCall: _failureCode!

GetValueAtIndex: index value: value
	"Private - Invoke the GetValueAtIndex() method of the COM object.

		HRESULT __stdcall GetValueAtIndex(
			[in]unsigned int index,
			[out, retval]ICoreWebView2ProcessExtendedInfo** value);"

	<virtual stdcall: hresult 5 dword ICoreWebView2ProcessExtendedInfo**>
	^self invalidCall: _failureCode! !

!ICoreWebView2ProcessExtendedInfoCollection categoriesForMethods!
get_Count:!**auto generated**!COM Interfaces-ICoreWebView2ProcessExtendedInfoCollection!private! !
GetValueAtIndex:value:!**auto generated**!COM Interfaces-ICoreWebView2ProcessExtendedInfoCollection!private! !
!

!ICoreWebView2ProcessExtendedInfoCollection class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ProcessExtendedInfoCollection'
		ICoreWebView2ProcessExtendedInfoCollection defineTemplate"

	self
		defineFunction: #get_Count:
			argumentTypes: 'dword*';
		defineFunction: #GetValueAtIndex:value:
			argumentTypes: 'dword ICoreWebView2ProcessExtendedInfo**'
! !

!ICoreWebView2ProcessExtendedInfoCollection class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

