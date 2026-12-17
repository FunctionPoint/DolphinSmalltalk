"Filed out from Dolphin Smalltalk"!

ICoreWebView2Profile8 subclass: #ICoreWebView2Profile9
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ICoreWebView2Profile9 guid: ( IID fromString: '{40c764d0-12fc-5d23-816d-971b353174c1}' )!

ICoreWebView2Profile9 comment: '`ICoreWebView2Profile9` is a wrapper class for the COM interface ''WebView2.ICoreWebView2Profile9'' generated from type information in the '''' library. It contains methods to invoke the member functions exposed by that interface.

The type library contains no documentation for this interface

** This comment was automatically generated from a type library. Delete this line to prevent any manual edits from being overwritten if the wrapper class is regenerated.

IDL definition follows:
```
[
	object, 
	uuid(40c764d0-12fc-5d23-816d-971b353174c1)
]
interface ICoreWebView2Profile9 : ICoreWebView2Profile8
 {
	[id(0x60090000), propget]
	HRESULT __stdcall AreWebViewScriptApisEnabledForServiceWorkers(
		[out, retval]long* value);
	[id(0x60090000), propput]
	HRESULT __stdcall AreWebViewScriptApisEnabledForServiceWorkers(
		[in]long value);
	[id(0x60090002), propget]
	HRESULT __stdcall ServiceWorkerManager(
		[out, retval]ICoreWebView2ServiceWorkerManager** value);
	[id(0x60090003), propget]
	HRESULT __stdcall SharedWorkerManager(
		[out, retval]ICoreWebView2SharedWorkerManager** value);
};
```
'!

!ICoreWebView2Profile9 categoriesForClass!COM-Interfaces!WebView2-Interfaces! !

!ICoreWebView2Profile9 methodsFor!

get_AreWebViewScriptApisEnabledForServiceWorkers: value
	"Private - Get the value of the 'AreWebViewScriptApisEnabledForServiceWorkers' property of the receiver.

		HRESULT __stdcall AreWebViewScriptApisEnabledForServiceWorkers(
			[out, retval]long* value);"

	<virtual stdcall: hresult 28 sdword*>
	^self invalidCall: _failureCode!

get_ServiceWorkerManager: value
	"Private - Get the value of the 'ServiceWorkerManager' property of the receiver.

		HRESULT __stdcall ServiceWorkerManager(
			[out, retval]ICoreWebView2ServiceWorkerManager** value);"

	<virtual stdcall: hresult 30 ICoreWebView2ServiceWorkerManager**>
	^self invalidCall: _failureCode!

get_SharedWorkerManager: value
	"Private - Get the value of the 'SharedWorkerManager' property of the receiver.

		HRESULT __stdcall SharedWorkerManager(
			[out, retval]ICoreWebView2SharedWorkerManager** value);"

	<virtual stdcall: hresult 31 ICoreWebView2SharedWorkerManager**>
	^self invalidCall: _failureCode!

put_AreWebViewScriptApisEnabledForServiceWorkers: value
	"Private - Set the value of the 'AreWebViewScriptApisEnabledForServiceWorkers' property of the object wrapped by the 
	 receiver to the <sdword> argument, value.

		HRESULT __stdcall AreWebViewScriptApisEnabledForServiceWorkers(
			[in]long value);"

	<virtual stdcall: hresult 29 sdword>
	^self invalidCall: _failureCode! !

!ICoreWebView2Profile9 categoriesForMethods!
get_AreWebViewScriptApisEnabledForServiceWorkers:!**auto generated**!COM Interfaces-ICoreWebView2Profile9!private! !
get_ServiceWorkerManager:!**auto generated**!COM Interfaces-ICoreWebView2Profile9!private! !
get_SharedWorkerManager:!**auto generated**!COM Interfaces-ICoreWebView2Profile9!private! !
put_AreWebViewScriptApisEnabledForServiceWorkers:!**auto generated**!COM Interfaces-ICoreWebView2Profile9!private! !
!

!ICoreWebView2Profile9 class methodsFor!

defineFunctions
	"Declare the virtual function table for the COM interface 'WebView2.ICoreWebView2Profile9'
		ICoreWebView2Profile9 defineTemplate"

	self
		defineFunction: #get_AreWebViewScriptApisEnabledForServiceWorkers:
			argumentTypes: 'sdword*';
		defineFunction: #put_AreWebViewScriptApisEnabledForServiceWorkers:
			argumentTypes: 'sdword';
		defineFunction: #get_ServiceWorkerManager:
			argumentTypes: 'ICoreWebView2ServiceWorkerManager**';
		defineFunction: #get_SharedWorkerManager:
			argumentTypes: 'ICoreWebView2SharedWorkerManager**'
! !

!ICoreWebView2Profile9 class categoriesForMethods!
defineFunctions!**auto generated**!initializing!public! !
!

