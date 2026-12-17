"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2FindOptions
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2FindOptions guid: ( IID fromString: '{e82e3b2b-a4af-5bc6-94c6-18b44157a16c}' )!

ICoreWebView2FindOptions comment: '`ICoreWebView2FindOptions` is a wrapper class for the COM interface ''WebView2.ICoreWebView2FindOptions'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(e82e3b2b-a4af-5bc6-94c6-18b44157a16c)
]
interface ICoreWebView2FindOptions : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall FindTerm(
		[out, retval]LPWSTR* value);
	[id(0x60010000), propput]
	HRESULT __stdcall FindTerm(
		[in]LPWSTR value);
	[id(0x60010002), propget]
	HRESULT __stdcall IsCaseSensitive(
		[out, retval]long* value);
	[id(0x60010002), propput]
	HRESULT __stdcall IsCaseSensitive(
		[in]long value);
	[id(0x60010004), propget]
	HRESULT __stdcall ShouldHighlightAllMatches(
		[out, retval]long* value);
	[id(0x60010004), propput]
	HRESULT __stdcall ShouldHighlightAllMatches(
		[in]long value);
	[id(0x60010006), propget]
	HRESULT __stdcall ShouldMatchWord(
		[out, retval]long* value);
	[id(0x60010006), propput]
	HRESULT __stdcall ShouldMatchWord(
		[in]long value);
	[id(0x60010008), propget]
	HRESULT __stdcall SuppressDefaultFindDialog(
		[out, retval]long* value);
	[id(0x60010008), propput]
	HRESULT __stdcall SuppressDefaultFindDialog(
		[in]long value);
};
```
'!

!ICoreWebView2FindOptions categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2FindOptions methodsFor!

get_FindTerm: value
	"Private - Get the value of the 'FindTerm' property of the receiver.

		HRESULT __stdcall FindTerm(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 4 lpwstr*>
	^self invalidCall: _failureCode!

get_IsCaseSensitive: value
	"Private - Get the value of the 'IsCaseSensitive' property of the receiver.

		HRESULT __stdcall IsCaseSensitive(
			[out, retval]long* value);"

	<virtual stdcall: hresult 6 sdword*>
	^self invalidCall: _failureCode!

get_ShouldHighlightAllMatches: value
	"Private - Get the value of the 'ShouldHighlightAllMatches' property of the receiver.

		HRESULT __stdcall ShouldHighlightAllMatches(
			[out, retval]long* value);"

	<virtual stdcall: hresult 8 sdword*>
	^self invalidCall: _failureCode!

get_ShouldMatchWord: value
	"Private - Get the value of the 'ShouldMatchWord' property of the receiver.

		HRESULT __stdcall ShouldMatchWord(
			[out, retval]long* value);"

	<virtual stdcall: hresult 10 sdword*>
	^self invalidCall: _failureCode!

get_SuppressDefaultFindDialog: value
	"Private - Get the value of the 'SuppressDefaultFindDialog' property of the receiver.

		HRESULT __stdcall SuppressDefaultFindDialog(
			[out, retval]long* value);"

	<virtual stdcall: hresult 12 sdword*>
	^self invalidCall: _failureCode!

put_FindTerm: value
	"Private - Set the value of the 'FindTerm' property of the object wrapped by the 
	 receiver to the <lpwstr> argument, value.

		HRESULT __stdcall FindTerm(
			[in]LPWSTR value);"

	<virtual stdcall: hresult 5 lpwstr>
	^self invalidCall: _failureCode!

put_IsCaseSensitive: value
	"Private - Set the value of the 'IsCaseSensitive' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall IsCaseSensitive(
			[in]long value);"

	<virtual stdcall: hresult 7 sdword>
	^self invalidCall: _failureCode!

put_ShouldHighlightAllMatches: value
	"Private - Set the value of the 'ShouldHighlightAllMatches' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall ShouldHighlightAllMatches(
			[in]long value);"

	<virtual stdcall: hresult 9 sdword>
	^self invalidCall: _failureCode!

put_ShouldMatchWord: value
	"Private - Set the value of the 'ShouldMatchWord' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall ShouldMatchWord(
			[in]long value);"

	<virtual stdcall: hresult 11 sdword>
	^self invalidCall: _failureCode!

put_SuppressDefaultFindDialog: value
	"Private - Set the value of the 'SuppressDefaultFindDialog' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall SuppressDefaultFindDialog(
			[in]long value);"

	<virtual stdcall: hresult 13 sdword>
	^self invalidCall: _failureCode! !

!ICoreWebView2FindOptions categoriesForMethods!
get_FindTerm:!**auto generated**!COM Interfaces-ICoreWebView2FindOptions!private! !
get_IsCaseSensitive:!**auto generated**!COM Interfaces-ICoreWebView2FindOptions!private! !
get_ShouldHighlightAllMatches:!**auto generated**!COM Interfaces-ICoreWebView2FindOptions!private! !
get_ShouldMatchWord:!**auto generated**!COM Interfaces-ICoreWebView2FindOptions!private! !
get_SuppressDefaultFindDialog:!**auto generated**!COM Interfaces-ICoreWebView2FindOptions!private! !
put_FindTerm:!**auto generated**!COM Interfaces-ICoreWebView2FindOptions!private! !
put_IsCaseSensitive:!**auto generated**!COM Interfaces-ICoreWebView2FindOptions!private! !
put_ShouldHighlightAllMatches:!**auto generated**!COM Interfaces-ICoreWebView2FindOptions!private! !
put_ShouldMatchWord:!**auto generated**!COM Interfaces-ICoreWebView2FindOptions!private! !
put_SuppressDefaultFindDialog:!**auto generated**!COM Interfaces-ICoreWebView2FindOptions!private! !
!

!ICoreWebView2FindOptions class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2FindOptions'
		ICoreWebView2FindOptions defineTemplate"

	self
		defineFunction: #get_FindTerm:
			argumentTypes: 'lpwstr*';
		defineFunction: #put_FindTerm:
			argumentTypes: 'lpwstr';
		defineFunction: #get_IsCaseSensitive:
			argumentTypes: 'sdword*';
		defineFunction: #put_IsCaseSensitive:
			argumentTypes: 'sdword';
		defineFunction: #get_ShouldHighlightAllMatches:
			argumentTypes: 'sdword*';
		defineFunction: #put_ShouldHighlightAllMatches:
			argumentTypes: 'sdword';
		defineFunction: #get_ShouldMatchWord:
			argumentTypes: 'sdword*';
		defineFunction: #put_ShouldMatchWord:
			argumentTypes: 'sdword';
		defineFunction: #get_SuppressDefaultFindDialog:
			argumentTypes: 'sdword*';
		defineFunction: #put_SuppressDefaultFindDialog:
			argumentTypes: 'sdword'
! !

!ICoreWebView2FindOptions class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

