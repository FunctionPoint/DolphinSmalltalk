"Filed out from Dolphin Smalltalk"!

ICoreWebView2EventArgs subclass: #ICoreWebView2SaveAsUIShowingEventArgs
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2SaveAsUIShowingEventArgs guid: ( IID fromString: '{55902952-0e0d-5aaa-a7d0-e833cdb34f62}' )!

ICoreWebView2SaveAsUIShowingEventArgs comment: '`ICoreWebView2SaveAsUIShowingEventArgs` is a wrapper class for the COM interface ''WebView2.ICoreWebView2SaveAsUIShowingEventArgs'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(55902952-0e0d-5aaa-a7d0-e833cdb34f62)
]
interface ICoreWebView2SaveAsUIShowingEventArgs : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall ContentMimeType(
		[out, retval]LPWSTR* value);
	[id(0x60010001), propput]
	HRESULT __stdcall Cancel(
		[in]long value);
	[id(0x60010001), propget]
	HRESULT __stdcall Cancel(
		[out, retval]long* value);
	[id(0x60010003), propput]
	HRESULT __stdcall SuppressDefaultDialog(
		[in]long value);
	[id(0x60010003), propget]
	HRESULT __stdcall SuppressDefaultDialog(
		[out, retval]long* value);
	[id(0x60010005)]
	HRESULT __stdcall GetDeferral(
		[out, retval]ICoreWebView2Deferral** value);
	[id(0x60010006), propput]
	HRESULT __stdcall SaveAsFilePath(
		[in]LPWSTR value);
	[id(0x60010006), propget]
	HRESULT __stdcall SaveAsFilePath(
		[out, retval]LPWSTR* value);
	[id(0x60010008), propput]
	HRESULT __stdcall AllowReplace(
		[in]long value);
	[id(0x60010008), propget]
	HRESULT __stdcall AllowReplace(
		[out, retval]long* value);
	[id(0x6001000a), propput]
	HRESULT __stdcall Kind(
		[in]COREWEBVIEW2_SAVE_AS_KIND value);
	[id(0x6001000a), propget]
	HRESULT __stdcall Kind(
		[out, retval]COREWEBVIEW2_SAVE_AS_KIND* value);
};
```
'!

!ICoreWebView2SaveAsUIShowingEventArgs categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2SaveAsUIShowingEventArgs methodsFor!

get_AllowReplace: value
	"Private - Get the value of the 'AllowReplace' property of the receiver.

		HRESULT __stdcall AllowReplace(
			[out, retval]long* value);"

	<virtual stdcall: hresult 13 sdword*>
	^self invalidCall: _failureCode!

get_Cancel: value
	"Private - Get the value of the 'Cancel' property of the receiver.

		HRESULT __stdcall Cancel(
			[out, retval]long* value);"

	<virtual stdcall: hresult 6 sdword*>
	^self invalidCall: _failureCode!

get_ContentMimeType: value
	"Private - Get the value of the 'ContentMimeType' property of the receiver.

		HRESULT __stdcall ContentMimeType(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 4 lpwstr*>
	^self invalidCall: _failureCode!

get_Kind: value
	"Private - Get the value of the 'Kind' property of the receiver.

		HRESULT __stdcall Kind(
			[out, retval]COREWEBVIEW2_SAVE_AS_KIND* value);"

	<virtual stdcall: hresult 15 sdword*>
	^self invalidCall: _failureCode!

get_SaveAsFilePath: value
	"Private - Get the value of the 'SaveAsFilePath' property of the receiver.

		HRESULT __stdcall SaveAsFilePath(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 11 lpwstr*>
	^self invalidCall: _failureCode!

get_SuppressDefaultDialog: value
	"Private - Get the value of the 'SuppressDefaultDialog' property of the receiver.

		HRESULT __stdcall SuppressDefaultDialog(
			[out, retval]long* value);"

	<virtual stdcall: hresult 8 sdword*>
	^self invalidCall: _failureCode!

GetDeferral: value
	"Private - Invoke the GetDeferral() method of the COM object.

		HRESULT __stdcall GetDeferral(
			[out, retval]ICoreWebView2Deferral** value);"

	<virtual stdcall: hresult 9 ICoreWebView2Deferral**>
	^self invalidCall: _failureCode!

put_AllowReplace: value
	"Private - Set the value of the 'AllowReplace' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall AllowReplace(
			[in]long value);"

	<virtual stdcall: hresult 12 sdword>
	^self invalidCall: _failureCode!

put_Cancel: value
	"Private - Set the value of the 'Cancel' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall Cancel(
			[in]long value);"

	<virtual stdcall: hresult 5 sdword>
	^self invalidCall: _failureCode!

put_Kind: value
	"Private - Set the value of the 'Kind' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall Kind(
			[in]COREWEBVIEW2_SAVE_AS_KIND value);"

	<virtual stdcall: hresult 14 sdword>
	^self invalidCall: _failureCode!

put_SaveAsFilePath: value
	"Private - Set the value of the 'SaveAsFilePath' property of the object wrapped by the 
	 receiver to the <lpwstr> argument, value.

		HRESULT __stdcall SaveAsFilePath(
			[in]LPWSTR value);"

	<virtual stdcall: hresult 10 lpwstr>
	^self invalidCall: _failureCode!

put_SuppressDefaultDialog: value
	"Private - Set the value of the 'SuppressDefaultDialog' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall SuppressDefaultDialog(
			[in]long value);"

	<virtual stdcall: hresult 7 sdword>
	^self invalidCall: _failureCode! !

!ICoreWebView2SaveAsUIShowingEventArgs categoriesForMethods!
get_AllowReplace:!**auto generated**!COM Interfaces-ICoreWebView2SaveAsUIShowingEventArgs!private! !
get_Cancel:!**auto generated**!COM Interfaces-ICoreWebView2SaveAsUIShowingEventArgs!private! !
get_ContentMimeType:!**auto generated**!COM Interfaces-ICoreWebView2SaveAsUIShowingEventArgs!private! !
get_Kind:!**auto generated**!COM Interfaces-ICoreWebView2SaveAsUIShowingEventArgs!private! !
get_SaveAsFilePath:!**auto generated**!COM Interfaces-ICoreWebView2SaveAsUIShowingEventArgs!private! !
get_SuppressDefaultDialog:!**auto generated**!COM Interfaces-ICoreWebView2SaveAsUIShowingEventArgs!private! !
GetDeferral:!**auto generated**!COM Interfaces-ICoreWebView2SaveAsUIShowingEventArgs!private! !
put_AllowReplace:!**auto generated**!COM Interfaces-ICoreWebView2SaveAsUIShowingEventArgs!private! !
put_Cancel:!**auto generated**!COM Interfaces-ICoreWebView2SaveAsUIShowingEventArgs!private! !
put_Kind:!**auto generated**!COM Interfaces-ICoreWebView2SaveAsUIShowingEventArgs!private! !
put_SaveAsFilePath:!**auto generated**!COM Interfaces-ICoreWebView2SaveAsUIShowingEventArgs!private! !
put_SuppressDefaultDialog:!**auto generated**!COM Interfaces-ICoreWebView2SaveAsUIShowingEventArgs!private! !
!

!ICoreWebView2SaveAsUIShowingEventArgs class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2SaveAsUIShowingEventArgs'
		ICoreWebView2SaveAsUIShowingEventArgs defineTemplate"

	self
		defineFunction: #get_ContentMimeType:
			argumentTypes: 'lpwstr*';
		defineFunction: #put_Cancel:
			argumentTypes: 'sdword';
		defineFunction: #get_Cancel:
			argumentTypes: 'sdword*';
		defineFunction: #put_SuppressDefaultDialog:
			argumentTypes: 'sdword';
		defineFunction: #get_SuppressDefaultDialog:
			argumentTypes: 'sdword*';
		defineFunction: #GetDeferral:
			argumentTypes: 'ICoreWebView2Deferral**';
		defineFunction: #put_SaveAsFilePath:
			argumentTypes: 'lpwstr';
		defineFunction: #get_SaveAsFilePath:
			argumentTypes: 'lpwstr*';
		defineFunction: #put_AllowReplace:
			argumentTypes: 'sdword';
		defineFunction: #get_AllowReplace:
			argumentTypes: 'sdword*';
		defineFunction: #put_Kind:
			argumentTypes: 'sdword';
		defineFunction: #get_Kind:
			argumentTypes: 'sdword*'
! !

!ICoreWebView2SaveAsUIShowingEventArgs class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

