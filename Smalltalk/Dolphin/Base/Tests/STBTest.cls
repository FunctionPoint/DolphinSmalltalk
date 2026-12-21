"Filed out from Dolphin Smalltalk"!

DolphinTest subclass: #STBTest
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

STBTest guid: ( GUID fromString: '{0e66d9d1-027f-4559-a87a-33e13ae709b8}' )!

STBTest comment: ''!

!STBTest categoriesForClass!Unclassified! !

!STBTest methodsFor!

testByteArray
	"#1483"

	#( #[] #[ 255 ] #[ 1 2 ] #[ 1 2 3 4 5 ] ) do: 
			[ :each |
			| a dessicated rehydrated s |
			s := 'abc'.
			a := Array
						with: each
						with: s
						with: each
						with: s
						with: 'def'.
			dessicated := a binaryStoreBytes.
			rehydrated := Object fromBinaryStoreBytes: dessicated.
			self assert: rehydrated equals: a.
			self assert: ( rehydrated at: 1 ) identicalTo: ( rehydrated at: 3 ).
			self assert: ( rehydrated at: 2 ) identicalTo: ( rehydrated at: 4 ).
			self deny: ( rehydrated at: 1 ) identicalTo: each ]!

testCharacters
	{$a.
		Character value: 128.
		Character value: 163.
		Character value: 255.
		$\x20AC.
		$\xCE0.
		$\x16F0.
		Character dolphin} do: 
				[ :each |
				| dessicated rehydrated |
				dessicated := each binaryStoreBytes.
				rehydrated := Object fromBinaryStoreBytes: dessicated.
				self assert: rehydrated equals: each ]!

testEmptyStream
	self should: [ Object fromBinaryStoreBytes: #[] ] raise: STBError!

testExistentClass
	| rehydrated dessicated |
	dessicated := self class binaryStoreBytes.
	rehydrated := Object fromBinaryStoreBytes: dessicated.
	self assert: rehydrated identicalTo: self class!

testIntegers
	"The prefix holds integers of 31 bits. Larger ones are saved as LargeIntegers, with the fewest 4-byte limbs that hold them, whatever the range of SmallIntegers."

	{-16r40000001 -> #[ 130 0 0 0 4 0 0 0 255 255 255 191 ].
		-16r40000000 -> #[ 1 0 0 128 ].
		-1 -> #[ 255 255 255 255 ].
		0 -> #[ 1 0 0 0 ].
		16r3FFFFFFF -> #[ 255 255 255 127 ].
		16r40000000 -> #[ 130 0 0 0 4 0 0 0 0 0 0 64 ].
		16r7FFFFFFF -> #[ 130 0 0 0 4 0 0 0 255 255 255 127 ].
		16r80000000 -> #[ 130 0 0 0 8 0 0 0 0 0 0 128 0 0 0 0 ].
		16r3FFFFFFFFFFFFFFF -> #[ 130 0 0 0 8 0 0 0 255 255 255 255 255 255 255 63 ].
		16r4000000000000000 -> #[ 130 0 0 0 8 0 0 0 0 0 0 0 0 0 0 64 ].
		-16r4000000000000000 -> #[ 130 0 0 0 8 0 0 0 0 0 0 0 0 0 0 192 ].
		-16r4000000000000001 -> #[ 130 0 0 0 8 0 0 0 255 255 255 255 255 255 255 191 ].
		16r8000000000000000 -> #[ 130 0 0 0 12 0 0 0 0 0 0 0 0 0 0 128 0 0 0 0 ]} do: 
				[ :each |
				| bytes integer pair |
				integer := each key.
				bytes := integer binaryStoreBytes.
				self assert: ( bytes copyFrom: 8 ) equals: each value.
				self assert: ( Object fromBinaryStoreBytes: bytes ) equals: integer.
				self assert: ( Object fromBinaryStoreBytes: bytes ) class identicalTo: integer class.
				pair := Object fromBinaryStoreBytes: ( Array with: integer with: integer ) binaryStoreBytes.
				self assert: pair equals: ( Array with: integer with: integer ).
				self assert: pair first identicalTo: pair last ]!

testIntegersNormalized
	"A LargeInteger in the stream that fits in a SmallInteger is read as one, also where the stream refers to it again."

	| integer bytes index out |
	integer := 16r40000000.
	bytes := ( Array with: integer with: integer ) binaryStoreBytes.
	index := bytes indexOfSubCollection: #[ 4 0 0 0 0 0 0 64 ].
	bytes
		replaceFrom: index + 4
		to: index + 7
		with: #[ 5 0 0 0 ]
		startingAt: 1.
	self assert: ( Object fromBinaryStoreBytes: bytes ) equals: #( 5 5 ).
	self assert: ( Object fromBinaryStoreBytes: bytes ) first identicalTo: 5.
	self assert: ( Object fromBinaryStoreBytes: bytes ) last identicalTo: 5.
	"The form that is used for a SmallInteger too large for the prefix"
	#( 5 -5 16r3FFFFFFF -16r40000000 ) do: 
			[ :each |
			out := STBOutFiler on: ByteArray writeStream.
			each stbSaveOn: out.
			bytes := out stream contents.
			self assert: ( bytes copyFrom: 8 to: 15 ) equals: #[ 130 0 0 0 4 0 0 0 ].
			self assert: ( Object fromBinaryStoreBytes: bytes ) identicalTo: each ]!

testIntegersInHashedCollections
	"Integers of more than 31 bits are saved as LargeIntegers, but must still be found by their hash when they have become SmallIntegers again."

	| integers set table |
	integers := {16r3FFFFFFF. 16r40000000. 16r80000000. 16r100000000. 2 ** 53. SmallInteger maximum. SmallInteger maximum + 1. 2 ** 64}.
	integers := integers , ( integers collect: [ :each | each negated ] ).
	set := Object fromBinaryStoreBytes: integers asSet binaryStoreBytes.
	table := LookupTable new.
	integers do: [ :each | table at: each put: each printString ].
	table := Object fromBinaryStoreBytes: table binaryStoreBytes.
	self assert: set size equals: integers size.
	integers do: 
			[ :each |
			self assert: ( set includes: each ).
			self assert: ( table at: each ) equals: each printString.
			self assert: ( set detect: [ :found | found = each ] ) class identicalTo: each class ]!

testInvalidStream
	self should: [ Object fromBinaryStoreBytes: #[ 0 0 0 0 0 ] ] raise: STBError!

testNonExistentClass
	| testClass |
	testClass := Object
				subclass: #STBTest_TestClass
				instanceVariableNames: 'a b c'
				classVariableNames: 'A B C'
				poolDictionaries: ''
				classInstanceVariableNames: ''.
	
	[ | rehydrated dessicated |
	dessicated := testClass binaryStoreBytes.
	testClass removeFromSystem.
	testClass := nil.
	rehydrated := Object fromBinaryStoreBytes: dessicated.
	( Smalltalk lookup: #ClassStub )
		ifNil: 
			[ "The class cannot be found so will be resolved to nil. Ought to be an error really, but this is the historic behavior."
			self assert: rehydrated isNil ]
		ifNotNil: [ :classStub | self assert: rehydrated classLocator key equals: 'STBTest_TestClass' ] ]
			ensure: [ Smalltalk at: #STBTest_TestClass ifPresent: [ :c | c removeFromSystem ] ]!

testSortedCollection
	| subject rehydrated dessicated sOriginal |
	subject := #( 'a' 'B' 'b' 'b' 'b' 'B' 'b' 'B' 'A' 'a' 'A' 'b' )
				asSortedCollectionUsing: MergesortAlgorithm new.
	sOriginal := subject asArray.
	dessicated := subject binaryStoreBytes.
	"Mergesort is stable, so resorting should not affect the order at all."
	subject reSort.
	self assert: subject asArray equals: sOriginal.
	rehydrated := Object fromBinaryStoreBytes: dessicated.
	self assert: rehydrated asArray equals: sOriginal.
	"If we didn't preserve a stable sort, then the order or sort-equal elements may not be preserved."
	rehydrated reSort.
	self assert: rehydrated asArray equals: sOriginal!

testStrings
	( #( #[ 97 98 99 32 194 163 49 50 ] #[ 111 195 177 97 ] #[ 195 161 114 118 195 173 122 116 117 114 111 32 116 195 188 107 195 182 114 102 195 186 114 195 179 103 195 169 112 ] #[ 97 0 98 ] #[ 208 186 209 128 208 176 208 186 208 190 208 183 209 143 208 177 209 128 209 139 ] #[ 230 150 135 229 173 151 229 140 150 227 129 145 ] #[ 208 188 208 176 208 185 208 188 209 131 208 189 208 184 209 134 208 176 ] #[ 239 189 129 239 189 130 239 189 131 ] )
		collect: [ :each | Utf8String fromByteArray: each ] ) do: 
				[ :each |
				| a dessicated rehydrated s |
				s := each asUtf16String.
				a := Array with: each with: s.
				dessicated := a binaryStoreBytes.
				rehydrated := Object fromBinaryStoreBytes: dessicated.
				self assert: rehydrated equals: a.
				self assert: rehydrated first equals: each.
				self assert: rehydrated second equals: s ]!

testSymbols
	"#1479"

	| a dessicated rehydrated s sym |
	sym := #testSymbols.
	s := 'a' , Character dolphin asUtf8String , 'Symbol'.
	a := {sym. s. sym. s. sym asString asSymbol. s asSymbol}.
	dessicated := a binaryStoreBytes.
	rehydrated := Object fromBinaryStoreBytes: dessicated.
	self assert: rehydrated equals: a.
	self assert: rehydrated first identicalTo: sym.
	self assert: ( rehydrated at: 5 ) identicalTo: sym.
	self assert: ( rehydrated at: 2 ) identicalTo: ( rehydrated at: 4 ).
	self assert: ( rehydrated at: 6 ) identicalTo: s asSymbol.

	"Try deserializing an old format stream"
	"#(#testSymbols 'abc' #testSymbols) binaryStoreBytes"
	dessicated := #[ 33 83 84 66 32 49 32 98 0 0 0 3 0 0 0 186 0 0 0 0 0 0 0 82 0 0 0 11 0 0 0 116 101 115 116 83 121 109 98 111 108 115 82 0 0 0 3 0 0 0 97 98 99 160 1 0 0 ].
	rehydrated := Object fromBinaryStoreBytes: dessicated.
	self assert: rehydrated equals: #( #testSymbols 'abc' #testSymbols ).
	self assert: rehydrated first identicalTo: rehydrated last.
	self assert: rehydrated first identicalTo: #testSymbols!

testTranscript
	| stb i t |
	i := Transcript identityHash.
	stb := Transcript binaryStoreBytes.
	t := Object fromBinaryStoreBytes: stb.
	self assert: t identityHash equals: i.
	self assert: t identicalTo: Transcript!

testUnconvertibleVersion
	"Data saved by an older version of a class, which has no converter for it, is refused with an STBError that names the class and the version."

	| testClass |
	testClass := Object
				subclass: #STBTest_TestClass
				instanceVariableNames: 'a b c'
				classVariableNames: ''
				poolDictionaries: ''
				classInstanceVariableNames: ''.

	[ | dessicated message |
	dessicated := testClass new binaryStoreBytes.
	"The class moves on to version 1, but has no conversion from version 0 (Class>>stbConvertFrom: answers nil)"
	testClass class compile: 'stbVersion ^1'.
	message := [ Object fromBinaryStoreBytes: dessicated ] on: STBError do: [ :ex | ex return: ex messageText ].
	self assert: message
		equals: '!!STB data contains a version 0 instance of STBTest_TestClass and is unable to convert it.' ]
			ensure: [ Smalltalk at: #STBTest_TestClass ifPresent: [ :c | c removeFromSystem ] ]! !

!STBTest categoriesForMethods!
testByteArray!public!unit tests! !
testCharacters!public!unit tests! !
testEmptyStream!public!unit tests! !
testExistentClass!public!unit tests! !
testIntegers!public!unit tests! !
testIntegersInHashedCollections!public!unit tests! !
testIntegersNormalized!public!unit tests! !
testInvalidStream!public!unit tests! !
testNonExistentClass!public!unit tests! !
testSortedCollection!public!unit tests! !
testStrings!public!unit tests! !
testSymbols!public!unit tests! !
testTranscript!public!unit tests! !
testUnconvertibleVersion!public!unit tests! !
!

