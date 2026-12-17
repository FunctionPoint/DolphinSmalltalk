"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventArgs subclass: #ICoreWebView2SaveFileSecurityCheckStartingEventArgs
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2SaveFileSecurityCheckStartingEventArgs guid: ( IID fromString: '{cf4ff1d1-5a67-5660-8d63-ef699881ea65}' )!

ICoreWebView2SaveFileSecurityCheckStartingEventArgs comment: '`ICoreWebView2SaveFileSecurityCheckStartingEventArgs` is a wrapper class for the COM interface ''WebView2.ICoreWebView2SaveFileSecurityCheckStartingEventArgs'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(cf4ff1d1-5a67-5660-8d63-ef699881ea65)
]
interface ICoreWebView2SaveFileSecurityCheckStartingEventArgs : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall CancelSave(
		[out, retval]long* value);
	[id(0x60010000), propput]
	HRESULT __stdcall CancelSave(
		[in]long value);
	[id(0x60010002), propget]
	HRESULT __stdcall DocumentOriginUri(
		[out, retval]LPWSTR* value);
	[id(0x60010003), propget]
	HRESULT __stdcall FileExtension(
		[out, retval]LPWSTR* value);
	[id(0x60010004), propget]
	HRESULT __stdcall FilePath(
		[out, retval]LPWSTR* value);
	[id(0x60010005), propget]
	HRESULT __stdcall SuppressDefaultPolicy(
		[out, retval]long* value);
	[id(0x60010005), propput]
	HRESULT __stdcall SuppressDefaultPolicy(
		[in]long value);
	[id(0x60010007)]
	HRESULT __stdcall GetDeferral(
		[out, retval]ICoreWebView2Deferral** value);
};
```
'!

!ICoreWebView2SaveFileSecurityCheckStartingEventArgs categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2SaveFileSecurityCheckStartingEventArgs methodsFor!

get_CancelSave: value
	"Private - Get the value of the 'CancelSave' property of the receiver.

		HRESULT __stdcall CancelSave(
			[out, retval]long* value);"

	<virtual stdcall: hresult 4 sdword*>
	^self invalidCall: _failureCode!

get_DocumentOriginUri: value
	"Private - Get the value of the 'DocumentOriginUri' property of the receiver.

		HRESULT __stdcall DocumentOriginUri(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 6 lpwstr*>
	^self invalidCall: _failureCode!

get_FileExtension: value
	"Private - Get the value of the 'FileExtension' property of the receiver.

		HRESULT __stdcall FileExtension(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 7 lpwstr*>
	^self invalidCall: _failureCode!

get_FilePath: value
	"Private - Get the value of the 'FilePath' property of the receiver.

		HRESULT __stdcall FilePath(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 8 lpwstr*>
	^self invalidCall: _failureCode!

get_SuppressDefaultPolicy: value
	"Private - Get the value of the 'SuppressDefaultPolicy' property of the receiver.

		HRESULT __stdcall SuppressDefaultPolicy(
			[out, retval]long* value);"

	<virtual stdcall: hresult 9 sdword*>
	^self invalidCall: _failureCode!

GetDeferral: value
	"Private - Invoke the GetDeferral() method of the COM object.

		HRESULT __stdcall GetDeferral(
			[out, retval]ICoreWebView2Deferral** value);"

	<virtual stdcall: hresult 11 ICoreWebView2Deferral**>
	^self invalidCall: _failureCode!

put_CancelSave: value
	"Private - Set the value of the 'CancelSave' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall CancelSave(
			[in]long value);"

	<virtual stdcall: hresult 5 sdword>
	^self invalidCall: _failureCode!

put_SuppressDefaultPolicy: value
	"Private - Set the value of the 'SuppressDefaultPolicy' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall SuppressDefaultPolicy(
			[in]long value);"

	<virtual stdcall: hresult 10 sdword>
	^self invalidCall: _failureCode! !

!ICoreWebView2SaveFileSecurityCheckStartingEventArgs categoriesForMethods!
get_CancelSave:!**auto generated**!COM Interfaces-ICoreWebView2SaveFileSecurityCheckStartingEventArgs!private! !
get_DocumentOriginUri:!**auto generated**!COM Interfaces-ICoreWebView2SaveFileSecurityCheckStartingEventArgs!private! !
get_FileExtension:!**auto generated**!COM Interfaces-ICoreWebView2SaveFileSecurityCheckStartingEventArgs!private! !
get_FilePath:!**auto generated**!COM Interfaces-ICoreWebView2SaveFileSecurityCheckStartingEventArgs!private! !
get_SuppressDefaultPolicy:!**auto generated**!COM Interfaces-ICoreWebView2SaveFileSecurityCheckStartingEventArgs!private! !
GetDeferral:!**auto generated**!COM Interfaces-ICoreWebView2SaveFileSecurityCheckStartingEventArgs!private! !
put_CancelSave:!**auto generated**!COM Interfaces-ICoreWebView2SaveFileSecurityCheckStartingEventArgs!private! !
put_SuppressDefaultPolicy:!**auto generated**!COM Interfaces-ICoreWebView2SaveFileSecurityCheckStartingEventArgs!private! !
!

!ICoreWebView2SaveFileSecurityCheckStartingEventArgs class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2SaveFileSecurityCheckStartingEventArgs'
		ICoreWebView2SaveFileSecurityCheckStartingEventArgs defineTemplate"

	self
		defineFunction: #get_CancelSave:
			argumentTypes: 'sdword*';
		defineFunction: #put_CancelSave:
			argumentTypes: 'sdword';
		defineFunction: #get_DocumentOriginUri:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_FileExtension:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_FilePath:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_SuppressDefaultPolicy:
			argumentTypes: 'sdword*';
		defineFunction: #put_SuppressDefaultPolicy:
			argumentTypes: 'sdword';
		defineFunction: #GetDeferral:
			argumentTypes: 'ICoreWebView2Deferral**'
! !

!ICoreWebView2SaveFileSecurityCheckStartingEventArgs class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

