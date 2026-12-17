"Filed out from Dolphin Smalltalk"!

ICoreWebView2Interface subclass: #ICoreWebView2Notification
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2Notification guid: ( IID fromString: '{b7434d98-6bc8-419d-9da5-fb5a96d4dacd}' )!

ICoreWebView2Notification comment: '`ICoreWebView2Notification` is a wrapper class for the COM interface ''WebView2.ICoreWebView2Notification'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(b7434d98-6bc8-419d-9da5-fb5a96d4dacd)
]
interface ICoreWebView2Notification : IUnknown
 {
	[id(0x60010000)]
	HRESULT __stdcall add_CloseRequested(
		[in]ICoreWebView2NotificationCloseRequestedEventHandler* eventHandler,
		[out]EventRegistrationToken* token);
	[id(0x60010001)]
	HRESULT __stdcall remove_CloseRequested(
		[in]EventRegistrationToken token);
	[id(0x60010002)]
	HRESULT __stdcall ReportShown();
	[id(0x60010003)]
	HRESULT __stdcall ReportClicked();
	[id(0x60010004)]
	HRESULT __stdcall ReportClosed();
	[id(0x60010005), propget]
	HRESULT __stdcall Body(
		[out, retval]LPWSTR* value);
	[id(0x60010006), propget]
	HRESULT __stdcall Direction(
		[out, retval]COREWEBVIEW2_TEXT_DIRECTION_KIND* value);
	[id(0x60010007), propget]
	HRESULT __stdcall Language(
		[out, retval]LPWSTR* value);
	[id(0x60010008), propget]
	HRESULT __stdcall Tag(
		[out, retval]LPWSTR* value);
	[id(0x60010009), propget]
	HRESULT __stdcall IconUri(
		[out, retval]LPWSTR* value);
	[id(0x6001000a), propget]
	HRESULT __stdcall title(
		[out, retval]LPWSTR* value);
	[id(0x6001000b), propget]
	HRESULT __stdcall BadgeUri(
		[out, retval]LPWSTR* value);
	[id(0x6001000c), propget]
	HRESULT __stdcall BodyImageUri(
		[out, retval]LPWSTR* value);
	[id(0x6001000d), propget]
	HRESULT __stdcall ShouldRenotify(
		[out, retval]long* value);
	[id(0x6001000e), propget]
	HRESULT __stdcall RequiresInteraction(
		[out, retval]long* value);
	[id(0x6001000f), propget]
	HRESULT __stdcall IsSilent(
		[out, retval]long* value);
	[id(0x60010010), propget]
	HRESULT __stdcall Timestamp(
		[out, retval]double* value);
	[id(0x60010011)]
	HRESULT __stdcall GetVibrationPattern(
		[out]unsigned int* Count,
		[out]unsigned __int64** vibrationPattern);
};
```
'!

!ICoreWebView2Notification categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2Notification methodsFor!

Add_CloseRequested: eventHandler token: token
	"Private - Invoke the add_CloseRequested() method of the COM object.

		HRESULT __stdcall add_CloseRequested(
			[in]ICoreWebView2NotificationCloseRequestedEventHandler* eventHandler,
			[out]EventRegistrationToken* token);"

	<virtual stdcall: hresult 4 ICoreWebView2NotificationCloseRequestedEventHandler* sqword*>
	^self invalidCall: _failureCode!

get_BadgeUri: value
	"Private - Get the value of the 'BadgeUri' property of the receiver.

		HRESULT __stdcall BadgeUri(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 15 lpwstr*>
	^self invalidCall: _failureCode!

get_Body: value
	"Private - Get the value of the 'Body' property of the receiver.

		HRESULT __stdcall Body(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 9 lpwstr*>
	^self invalidCall: _failureCode!

get_BodyImageUri: value
	"Private - Get the value of the 'BodyImageUri' property of the receiver.

		HRESULT __stdcall BodyImageUri(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 16 lpwstr*>
	^self invalidCall: _failureCode!

get_Direction: value
	"Private - Get the value of the 'Direction' property of the receiver.

		HRESULT __stdcall Direction(
			[out, retval]COREWEBVIEW2_TEXT_DIRECTION_KIND* value);"

	<virtual stdcall: hresult 10 sdword*>
	^self invalidCall: _failureCode!

get_IconUri: value
	"Private - Get the value of the 'IconUri' property of the receiver.

		HRESULT __stdcall IconUri(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 13 lpwstr*>
	^self invalidCall: _failureCode!

get_IsSilent: value
	"Private - Get the value of the 'IsSilent' property of the receiver.

		HRESULT __stdcall IsSilent(
			[out, retval]long* value);"

	<virtual stdcall: hresult 19 sdword*>
	^self invalidCall: _failureCode!

get_Language: value
	"Private - Get the value of the 'Language' property of the receiver.

		HRESULT __stdcall Language(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 11 lpwstr*>
	^self invalidCall: _failureCode!

get_RequiresInteraction: value
	"Private - Get the value of the 'RequiresInteraction' property of the receiver.

		HRESULT __stdcall RequiresInteraction(
			[out, retval]long* value);"

	<virtual stdcall: hresult 18 sdword*>
	^self invalidCall: _failureCode!

get_ShouldRenotify: value
	"Private - Get the value of the 'ShouldRenotify' property of the receiver.

		HRESULT __stdcall ShouldRenotify(
			[out, retval]long* value);"

	<virtual stdcall: hresult 17 sdword*>
	^self invalidCall: _failureCode!

get_Tag: value
	"Private - Get the value of the 'Tag' property of the receiver.

		HRESULT __stdcall Tag(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 12 lpwstr*>
	^self invalidCall: _failureCode!

get_Timestamp: value
	"Private - Get the value of the 'Timestamp' property of the receiver.

		HRESULT __stdcall Timestamp(
			[out, retval]double* value);"

	<virtual stdcall: hresult 20 double*>
	^self invalidCall: _failureCode!

get_title: value
	"Private - Get the value of the 'title' property of the receiver.

		HRESULT __stdcall title(
			[out, retval]LPWSTR* value);"

	<virtual stdcall: hresult 14 lpwstr*>
	^self invalidCall: _failureCode!

GetVibrationPattern: count vibrationPattern: vibrationPattern
	"Private - Invoke the GetVibrationPattern() method of the COM object.

		HRESULT __stdcall GetVibrationPattern(
			[out]unsigned int* Count,
			[out]unsigned __int64** vibrationPattern);"

	<virtual stdcall: hresult 21 dword* qword**>
	^self invalidCall: _failureCode!

Remove_CloseRequested: token
	"Private - Invoke the remove_CloseRequested() method of the COM object.

		HRESULT __stdcall remove_CloseRequested(
			[in]EventRegistrationToken token);"

	<virtual stdcall: hresult 5 sqword>
	^self invalidCall: _failureCode!

ReportClicked
	"Private - Invoke the ReportClicked() method of the COM object.

		HRESULT __stdcall ReportClicked();"

	<virtual stdcall: hresult 7>
	^self invalidCall: _failureCode!

ReportClosed
	"Private - Invoke the ReportClosed() method of the COM object.

		HRESULT __stdcall ReportClosed();"

	<virtual stdcall: hresult 8>
	^self invalidCall: _failureCode!

ReportShown
	"Private - Invoke the ReportShown() method of the COM object.

		HRESULT __stdcall ReportShown();"

	<virtual stdcall: hresult 6>
	^self invalidCall: _failureCode! !

!ICoreWebView2Notification categoriesForMethods!
Add_CloseRequested:token:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
get_BadgeUri:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
get_Body:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
get_BodyImageUri:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
get_Direction:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
get_IconUri:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
get_IsSilent:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
get_Language:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
get_RequiresInteraction:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
get_ShouldRenotify:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
get_Tag:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
get_Timestamp:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
get_title:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
GetVibrationPattern:vibrationPattern:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
Remove_CloseRequested:!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
ReportClicked!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
ReportClosed!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
ReportShown!**auto generated**!COM Interfaces-ICoreWebView2Notification!private! !
!

!ICoreWebView2Notification class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2Notification'
		ICoreWebView2Notification defineTemplate"

	self
		defineFunction: #Add_CloseRequested:token:
			argumentTypes: 'ICoreWebView2NotificationCloseRequestedEventHandler* sqword*';
		defineFunction: #Remove_CloseRequested:
			argumentTypes: 'sqword';
		defineFunction: #ReportShown;
		defineFunction: #ReportClicked;
		defineFunction: #ReportClosed;
		defineFunction: #get_Body:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_Direction:
			argumentTypes: 'sdword*';
		defineFunction: #get_Language:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_Tag:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_IconUri:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_title:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_BadgeUri:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_BodyImageUri:
			argumentTypes: 'lpwstr*';
		defineFunction: #get_ShouldRenotify:
			argumentTypes: 'sdword*';
		defineFunction: #get_RequiresInteraction:
			argumentTypes: 'sdword*';
		defineFunction: #get_IsSilent:
			argumentTypes: 'sdword*';
		defineFunction: #get_Timestamp:
			argumentTypes: 'double*';
		defineFunction: #GetVibrationPattern:vibrationPattern:
			argumentTypes: 'dword* qword**'
! !

!ICoreWebView2Notification class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

