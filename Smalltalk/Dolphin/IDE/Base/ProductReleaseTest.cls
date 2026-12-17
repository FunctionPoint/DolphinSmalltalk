"Filed out from Dolphin Smalltalk"!

DolphinTest subclass: #ProductReleaseTest
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ProductReleaseTest guid: ( GUID fromString: '{685d25f7-ba9b-419b-af63-61526013895c}' )!

ProductReleaseTest comment: ''!

!ProductReleaseTest categoriesForClass!Unclassified! !

!ProductReleaseTest methodsFor!

checkNoClass: aSymbol
	self specialAssert: ( Smalltalk lookup: aSymbol ) isNil!

isReleased
	^( Smalltalk lookup: #DolphinOAEdition ) isNil!

specialAssert: aBoolean 
	"Private - In an released development environment assert that aBoolean is true. In an OA development
	environment assert that aBoolean is false"

	self assert: ( self isReleased ifTrue: [ aBoolean ] ifFalse: [ aBoolean not ] )!

testApplicationName
	"The product is called just Dolphin Smalltalk, with no edition"

	self assert: SessionManager current applicationName equals: 'Dolphin Smalltalk'!

testCompilationFailures
	| failed |
	failed := '*-compilation failures' asMethodCategory methods.
	self assert: failed asArray equals: #()!

testProductContents
	"Each package of the product is listed once, with the path that it was loaded from"

	| contents wrong |
	contents := DolphinProduct new contents.
	self assert: ( contents collect: [ :each | each asLowercase ] ) asSet size equals: contents size.
	wrong := contents reject: 
					[ :each |
					| package |
					package := Package manager packageNamed: ( File splitStemFrom: each ) ifNone: [].
					package notNil and: 
							[ ( File splitPathFrom: package packageFileName )
								sameAs: ( File splitPathFrom: ( FileLocator installRelative localFileSpecFor: each ) ) ] ].
	self assert: wrong asArray equals: #()! !

!ProductReleaseTest categoriesForMethods!
checkNoClass:!public!unit tests! !
isReleased!private!unit tests! !
specialAssert:!private!unit tests! !
testApplicationName!public!unit tests! !
testCompilationFailures!public!unit tests! !
testProductContents!public!unit tests! !
!

