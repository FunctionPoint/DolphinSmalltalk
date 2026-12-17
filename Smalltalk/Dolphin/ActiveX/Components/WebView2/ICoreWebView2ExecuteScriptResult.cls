"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2ExecuteScriptResult
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2ExecuteScriptResult guid: ( IID fromString: '{0ce15963-3698-4df7-9399-71ed6cdd8c9f}' )!

ICoreWebView2ExecuteScriptResult comment: '`ICoreWebView2ExecuteScriptResult` is a wrapper class for the COM interface ''WebView2.ICoreWebView2ExecuteScriptResult'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(0ce15963-3698-4df7-9399-71ed6cdd8c9f)
]
interface ICoreWebView2ExecuteScriptResult : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall Succeeded(
		[out, retval]long* value);
	[id(0x60010001), propget]
	HRESULT __stdcall ResultAsJson(
		[out, retval]LPWSTR* jsonResult);
	[id(0x60010002)]
	HRESULT __stdcall TryGetResultAsString(
		[out]LPWSTR* stringResult,
		[out]long* value);
	[id(0x60010003), propget]
	HRESULT __stdcall Exception(
		[out, retval]ICoreWebView2ScriptException** Exception);
};
```
'!

!ICoreWebView2ExecuteScriptResult categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2ExecuteScriptResult methodsFor!

get_Exception: exception
	"Private - Get the value of the 'Exception' property of the receiver.

		HRESULT __stdcall Exception(
			[out, retval]ICoreWebView2ScriptException** Exception);"

	<virtual stdcall: hresult 7 ICoreWebView2ScriptException**>
	^self invalidCall: _failureCode!

get_ResultAsJson: jsonResult
	"Private - Get the value of the 'ResultAsJson' property of the receiver.

		HRESULT __stdcall ResultAsJson(
			[out, retval]LPWSTR* jsonResult);"

	<virtual stdcall: hresult 5 lpwstr*>
	^self invalidCall: _failureCode!

get_Succeeded: value
	"Private - Get the value of the 'Succeeded' property of the receiver.

		HRESULT __stdcall Succeeded(
			[out, retval]long* value);"

	<virtual stdcall: hresult 4 sdword*>
	^self invalidCall: _failureCode!

TryGetResultAsString: stringResult value: value
	"Private - Invoke the TryGetResultAsString() method of the COM object.

		HRESULT __stdcall TryGetResultAsString(
			[out]LPWSTR* stringResult,
			[out]long* value);"

	<virtual stdcall: hresult 6 lpwstr* sdword*>
	^self invalidCall: _failureCode! !

!ICoreWebView2ExecuteScriptResult categoriesForMethods!
get_Exception:!**auto generated**!COM Interfaces-ICoreWebView2ExecuteScriptResult!private! !
get_ResultAsJson:!**auto generated**!COM Interfaces-ICoreWebView2ExecuteScriptResult!private! !
get_Succeeded:!**auto generated**!COM Interfaces-ICoreWebView2ExecuteScriptResult!private! !
TryGetResultAsString:value:!**auto generated**!COM Interfaces-ICoreWebView2ExecuteScriptResult!private! !
!

!ICoreWebView2ExecuteScriptResult class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2ExecuteScriptResult'
		ICoreWebView2ExecuteScriptResult defineTemplate"

	self
		defineFunction: #get_Succeeded:
			argumentTypes: 'sdword*';
		defineFunction: #get_ResultAsJson:
			argumentTypes: 'lpwstr*';
		defineFunction: #TryGetResultAsString:value:
			argumentTypes: 'lpwstr* sdword*';
		defineFunction: #get_Exception:
			argumentTypes: 'ICoreWebView2ScriptException**'
! !

!ICoreWebView2ExecuteScriptResult class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

