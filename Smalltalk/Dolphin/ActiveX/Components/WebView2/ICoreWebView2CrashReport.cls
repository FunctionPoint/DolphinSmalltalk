"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2CrashReport
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2CrashReport guid: ( IID fromString: '{74128fe8-5080-5f46-941d-fb747b0bcd62}' )!

ICoreWebView2CrashReport comment: '`ICoreWebView2CrashReport` is a wrapper class for the COM interface ''WebView2.ICoreWebView2CrashReport'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(74128fe8-5080-5f46-941d-fb747b0bcd62)
]
interface ICoreWebView2CrashReport : IUnknown
 {
	[id(0x60010000), propget]
	HRESULT __stdcall BucketId(
		[out, retval]LPWSTR* value);
	[id(0x60010001), propget]
	HRESULT __stdcall CrashReportId(
		[out, retval]LPWSTR* value);
	[id(0x60010002), propget]
	HRESULT __stdcall ExceptionCode(
		[out, retval]unsigned int* value);
	[id(0x60010003), propget]
	HRESULT __stdcall FaultOffset(
		[out, retval]unsigned __int64* value);
	[id(0x60010004), propget]
	HRESULT __stdcall FaultingModuleName(
		[out, retval]LPWSTR* value);
	[id(0x60010005), propget]
	HRESULT __stdcall FaultingModuleVersion(
		[out, retval]LPWSTR* value);
	[id(0x60010006), propget]
	HRESULT __stdcall ReportTime(
		[out, retval]unsigned __int64* value);
};
```
'!

!ICoreWebView2CrashReport categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2CrashReport methodsFor!

get_BucketId: value
	"Private - Get the value of the 'BucketId' property of the receiver.

		HRESULT __stdcall BucketId(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 4 lpwstr*>
	^self invalidCall: _failureCode!

get_CrashReportId: value
	"Private - Get the value of the 'CrashReportId' property of the receiver.

		HRESULT __stdcall CrashReportId(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 5 lpwstr*>
	^self invalidCall: _failureCode!

get_ExceptionCode: value
	"Private - Get the value of the 'ExceptionCode' property of the receiver.

		HRESULT __stdcall ExceptionCode(
			[out, retval]unsigned int* value);"

	<virtual stdcall: hresult 6 dword*>
	^self invalidCall: _failureCode!

get_FaultingModuleName: value
	"Private - Get the value of the 'FaultingModuleName' property of the receiver.

		HRESULT __stdcall FaultingModuleName(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 8 lpwstr*>
	^self invalidCall: _failureCode!

get_FaultingModuleVersion: value
	"Private - Get the value of the 'FaultingModuleVersion' property of the receiver.

		HRESULT __stdcall FaultingModuleVersion(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 9 lpwstr*>
	^self invalidCall: _failureCode!

get_FaultOffset: value
	"Private - Get the value of the 'FaultOffset' property of the receiver.

		HRESULT __stdcall FaultOffset(
			[out, retval]unsigned __int64* value);"

	<virtual stdcall: hresult 7 qword*>
	^self invalidCall: _failureCode!

get_ReportTime: value
	"Private - Get the value of the 'ReportTime' property of the receiver.

		HRESULT __stdcall ReportTime(
			[out, retval]unsigned __int64* value);"

	<virtual stdcall: hresult 10 qword*>
	^self invalidCall: _failureCode! !

!ICoreWebView2CrashReport categoriesForMethods!
get_BucketId:!**auto generated**!COM Interfaces-ICoreWebView2CrashReport!private! !
get_CrashReportId:!**auto generated**!COM Interfaces-ICoreWebView2CrashReport!private! !
get_ExceptionCode:!**auto generated**!COM Interfaces-ICoreWebView2CrashReport!private! !
get_FaultingModuleName:!**auto generated**!COM Interfaces-ICoreWebView2CrashReport!private! !
get_FaultingModuleVersion:!**auto generated**!COM Interfaces-ICoreWebView2CrashReport!private! !
get_FaultOffset:!**auto generated**!COM Interfaces-ICoreWebView2CrashReport!private! !
get_ReportTime:!**auto generated**!COM Interfaces-ICoreWebView2CrashReport!private! !
!

!ICoreWebView2CrashReport class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2CrashReport'
		ICoreWebView2CrashReport defineTemplate"

	self
		defineFunction: #get_BucketId:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_CrashReportId:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_ExceptionCode:
			argumentTypes: 'dword*';
		defineFunction: #get_FaultOffset:
			argumentTypes: 'qword*';
		defineFunction: #get_FaultingModuleName:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_FaultingModuleVersion:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_ReportTime:
			argumentTypes: 'qword*'
! !

!ICoreWebView2CrashReport class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

