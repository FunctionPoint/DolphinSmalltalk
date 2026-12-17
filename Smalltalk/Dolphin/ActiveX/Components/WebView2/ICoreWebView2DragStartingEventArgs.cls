"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventArgs subclass: #ICoreWebView2DragStartingEventArgs
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2DragStartingEventArgs guid: ( IID fromString: '{8b8d9c7e-2f1a-4e6b-9d5a-3c8f7b9e1a2d}' )!

ICoreWebView2DragStartingEventArgs comment: '`ICoreWebView2DragStartingEventArgs` is a wrapper class for the COM interface ''WebView2.ICoreWebView2DragStartingEventArgs'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(8b8d9c7e-2f1a-4e6b-9d5a-3c8f7b9e1a2d)
]
interface ICoreWebView2DragStartingEventArgs : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall AllowedDropEffects(
		[out, retval]unsigned long* value);
	[id(0x60010001), propget]
	HRESULT __stdcall Data(
		[out, retval]IDataObject** value);
	[id(0x60010002), propget]
	HRESULT __stdcall Handled(
		[out, retval]long* value);
	[id(0x60010002), propput]
	HRESULT __stdcall Handled(
		[in]long value);
	[id(0x60010004), propget]
	HRESULT __stdcall Position(
		[out, retval]POINT* value);
	[id(0x60010005)]
	HRESULT __stdcall GetDeferral(
		[out, retval]ICoreWebView2Deferral** value);
};
```
'!

!ICoreWebView2DragStartingEventArgs categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2DragStartingEventArgs methodsFor!

get_AllowedDropEffects: value
	"Private - Get the value of the 'AllowedDropEffects' property of the receiver.

		HRESULT __stdcall AllowedDropEffects(
			[out, retval]unsigned long* value);"

	<virtual stdcall: hresult 4 dword*>
	^self invalidCall: _failureCode!

get_Data: value
	"Private - Get the value of the 'Data' property of the receiver.

		HRESULT __stdcall Data(
			[out, retval]IDataObject** value);"

	<virtual stdcall: hresult 5 IDataObject**>
	^self invalidCall: _failureCode!

get_Handled: value
	"Private - Get the value of the 'Handled' property of the receiver.

		HRESULT __stdcall Handled(
			[out, retval]long* value);"

	<virtual stdcall: hresult 6 sdword*>
	^self invalidCall: _failureCode!

get_Position: value
	"Private - Get the value of the 'Position' property of the receiver.

		HRESULT __stdcall Position(
			[out, retval]POINT* value);"

	<virtual stdcall: hresult 8 POINTL*>
	^self invalidCall: _failureCode!

GetDeferral: value
	"Private - Invoke the GetDeferral() method of the COM object.

		HRESULT __stdcall GetDeferral(
			[out, retval]ICoreWebView2Deferral** value);"

	<virtual stdcall: hresult 9 ICoreWebView2Deferral**>
	^self invalidCall: _failureCode!

put_Handled: value
	"Private - Set the value of the 'Handled' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall Handled(
			[in]long value);"

	<virtual stdcall: hresult 7 sdword>
	^self invalidCall: _failureCode! !

!ICoreWebView2DragStartingEventArgs categoriesForMethods!
get_AllowedDropEffects:!**auto generated**!COM Interfaces-ICoreWebView2DragStartingEventArgs!private! !
get_Data:!**auto generated**!COM Interfaces-ICoreWebView2DragStartingEventArgs!private! !
get_Handled:!**auto generated**!COM Interfaces-ICoreWebView2DragStartingEventArgs!private! !
get_Position:!**auto generated**!COM Interfaces-ICoreWebView2DragStartingEventArgs!private! !
GetDeferral:!**auto generated**!COM Interfaces-ICoreWebView2DragStartingEventArgs!private! !
put_Handled:!**auto generated**!COM Interfaces-ICoreWebView2DragStartingEventArgs!private! !
!

!ICoreWebView2DragStartingEventArgs class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2DragStartingEventArgs'
		ICoreWebView2DragStartingEventArgs defineTemplate"

	self
		defineFunction: #get_AllowedDropEffects:
			argumentTypes: 'dword*';
		defineFunction: #get_Data:
			argumentTypes: 'IDataObject**';
		defineFunction: #get_Handled:
			argumentTypes: 'sdword*';
		defineFunction: #put_Handled:
			argumentTypes: 'sdword';
		defineFunction: #get_Position:
			argumentTypes: 'POINTL*';
		defineFunction: #GetDeferral:
			argumentTypes: 'ICoreWebView2Deferral**'
! !

!ICoreWebView2DragStartingEventArgs class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

