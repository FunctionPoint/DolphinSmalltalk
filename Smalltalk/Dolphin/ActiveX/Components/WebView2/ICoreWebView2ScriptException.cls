"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2ScriptException
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ScriptException guid: ( IID fromString: '{054dae00-84a3-49ff-bc17-4012a90bc9fd}' )!

ICoreWebView2ScriptException comment: '`ICoreWebView2ScriptException` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ScriptException'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(054dae00-84a3-49ff-bc17-4012a90bc9fd)
]
interface ICoreWebView2ScriptException : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall LineNumber(
		[out, retval]unsigned int* value);
	[id(0x60010001), propget]
	HRESULT __stdcall ColumnNumber(
		[out, retval]unsigned int* value);
	[id(0x60010002), propget]
	HRESULT __stdcall name(
		[out, retval]LPWSTR* value);
	[id(0x60010003), propget]
	HRESULT __stdcall Message(
		[out, retval]LPWSTR* value);
	[id(0x60010004), propget]
	HRESULT __stdcall ToJson(
		[out, retval]LPWSTR* value);
};
```
'!

!ICoreWebView2ScriptException categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ScriptException methodsFor!

get_ColumnNumber: value
	"Private - Get the value of the 'ColumnNumber' property of the receiver.

		HRESULT __stdcall ColumnNumber(
			[out, retval]unsigned int* value);"

	<virtual stdcall: hresult 5 dword*>
	^self invalidCall: _failureCode!

get_LineNumber: value
	"Private - Get the value of the 'LineNumber' property of the receiver.

		HRESULT __stdcall LineNumber(
			[out, retval]unsigned int* value);"

	<virtual stdcall: hresult 4 dword*>
	^self invalidCall: _failureCode!

get_Message: value
	"Private - Get the value of the 'Message' property of the receiver.

		HRESULT __stdcall Message(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 7 lpwstr*>
	^self invalidCall: _failureCode!

get_name: value
	"Private - Get the value of the 'name' property of the receiver.

		HRESULT __stdcall name(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 6 lpwstr*>
	^self invalidCall: _failureCode!

get_ToJson: value
	"Private - Get the value of the 'ToJson' property of the receiver.

		HRESULT __stdcall ToJson(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 8 lpwstr*>
	^self invalidCall: _failureCode! !

!ICoreWebView2ScriptException categoriesForMethods!
get_ColumnNumber:!**auto generated**!COM Interfaces-ICoreWebView2ScriptException!private! !
get_LineNumber:!**auto generated**!COM Interfaces-ICoreWebView2ScriptException!private! !
get_Message:!**auto generated**!COM Interfaces-ICoreWebView2ScriptException!private! !
get_name:!**auto generated**!COM Interfaces-ICoreWebView2ScriptException!private! !
get_ToJson:!**auto generated**!COM Interfaces-ICoreWebView2ScriptException!private! !
!

!ICoreWebView2ScriptException class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ScriptException'
		ICoreWebView2ScriptException defineTemplate"

	self
		defineFunction: #get_LineNumber:
			argumentTypes: 'dword*';
		defineFunction: #get_ColumnNumber:
			argumentTypes: 'dword*';
		defineFunction: #get_name:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_Message:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_ToJson:
			argumentTypes: 'lpwstr*'
! !

!ICoreWebView2ScriptException class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

