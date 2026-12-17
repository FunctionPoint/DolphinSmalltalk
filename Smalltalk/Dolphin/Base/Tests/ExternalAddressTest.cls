"Filed out from Dolphin Smalltalk"!

DolphinTest subclass: #ExternalAddressTest
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ExternalAddressTest guid: ( GUID fromString: '{55d8e17d-e5d8-4060-b20d-34dd8826180f}' )!

ExternalAddressTest comment: ''!

!ExternalAddressTest categoriesForClass!Unclassified! !

!ExternalAddressTest methodsFor!

stringFromAddressTestClass: aStringClass
	| abc abc2 |
	abc := aStringClass fromString: 'abc'.
	abc2 := aStringClass fromAddress: abc yourAddress.
	self deny: abc identicalTo: abc2.
	self assert: abc asString equals: abc2 asString.
	abc := nil.
	MemoryManager current collectGarbage.
	self assert: abc2 asString equals: 'abc'!

testExternalAddressAtAddress
	self assert: ( ExternalAddress fromAddress: 1 ) asInteger equals: 1!

testExternalAddressFromAddress
	self assert: ( ExternalAddress fromAddress: 1 ) asInteger equals: 1!

testIndirectIntegerAccessors
	"The integer accessors of an ExternalAddress read and write the memory it points at, not its own bytes"

	| bytes address |
	bytes := ByteArray newFixed: 16.
	address := ExternalAddress fromInteger: bytes yourAddress.
	address qwordAtOffset: 8 put: 16rFEDCBA9876543210.
	self assert: ( bytes qwordAtOffset: 8 ) equals: 16rFEDCBA9876543210.
	self assert: ( address qwordAtOffset: 8 ) equals: 16rFEDCBA9876543210.
	self assert: ( address sqwordAtOffset: 8 ) equals: 16rFEDCBA9876543210 - ( 1 bitShift: 64 ).
	address sqwordAtOffset: 0 put: -2.
	self assert: ( bytes sqwordAtOffset: 0 ) equals: -2.
	self assert: ( address sqwordAtOffset: 0 ) equals: -2.
	self assert: ( address qwordAtOffset: 0 ) equals: 16rFFFFFFFFFFFFFFFE.
	address uintPtrAtOffset: 0 put: 16r123456789A.
	self assert: ( address uintPtrAtOffset: 0 ) equals: 16r123456789A.
	self assert: ( bytes uintPtrAtOffset: 0 ) equals: 16r123456789A.
	"Its own value"
	self assert: address asInteger equals: bytes yourAddress!

testREFGUIDfromAddress
	| g ref |
	g := GUID newUnique.
	ref := REFGUID fromAddress: g yourAddress.
	self assert: g equals: ref.
	self assert: g yourAddress equals: ref yourAddress.
	self assert: g asString equals: ref asString!

testStbRoundTrip
	| subject bytes rehydrated |
	subject := ExternalAddress fromInteger: 16rDEADBEEF.
	bytes := subject binaryStoreBytes.
	rehydrated := Object fromBinaryStoreBytes: bytes.
	"Addresses are never saved in STB - we always get back nil"
	self assertIsNil: rehydrated!

testStringsFromAddress
	{AnsiString. Utf8String. Utf16String} do: 
			[ :each |
			self stringFromAddressTestClass: each.
			self assertIsNil: ( each fromAddress: nil ).
			self assertIsNil: ( each fromAddress: 0 ) ]! !

!ExternalAddressTest categoriesForMethods!
stringFromAddressTestClass:!helpers!public! !
testExternalAddressAtAddress!public!unit tests! !
testExternalAddressFromAddress!public!unit tests! !
testIndirectIntegerAccessors!public!unit tests! !
testREFGUIDfromAddress!public!unit tests! !
testStbRoundTrip!public!unit tests! !
testStringsFromAddress!public!unit tests! !
!

