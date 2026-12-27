"Filed out from Dolphin Smalltalk"!

DolphinTest subclass: #ProductBuilderTest
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ProductBuilderTest guid: ( GUID fromString: '{bb7eade9-21dd-4227-a48c-1caa4565e52b}' )!

ProductBuilderTest comment: 'Checks that the classes and methods of the product have what their files give them, as the VM reads the files (ProductBuilder>>readProduct).'!

!ProductBuilderTest categoriesForClass!Unclassified! !

!ProductBuilderTest methodsFor!

testBaseCategories
	"The VM builds the base package without categories, which
	ProductBuilder>>completeBase gives it: each class and method of the base
	package has one."

	Object owningPackage classes do: 
			[ :each |
			self deny: each categories isEmpty.
			{ each. each class } do: 
					[ :behavior |
					behavior methodDictionary
						do: [ :method | self deny: ( method categories reject: [ :category | category isPrivacy ] ) isEmpty ] ] ]!

testClasses
	"Each class of the product has the comment, categories and protocols of its
	class file: a class without categories is unclassified, and one whose
	superclass has a protocol already has it too."

	ProductBuilder new readProduct do: 
			[ :package |
			( package at: 17 ) do: 
					[ :each |
					| class categories |
					class := Smalltalk at: ( each at: 1 ) asSymbol.
					( each at: 10 ) ifNotNil: [ :comment | self assert: class comment equals: comment ].
					categories := ( each at: 11 ) isEmpty ifTrue: [ #( 'Unclassified' ) ] ifFalse: [ each at: 11 ].
					self assert: ( class categories collect: [ :category | category name asString ] ) asSet
						equals: ( categories collect: [ :name | name asString ] ) asSet.
					( each at: 13 ) do: 
							[ :protocol |
							| behavior |
							behavior := ( protocol at: 2 ) ifTrue: [ class class ] ifFalse: [ class ].
							self assert: ( behavior conformsToProtocol: ( protocol at: 1 ) asSymbol ) ] ] ]!

testIsUserPackage
	"A package is the user's if it is in one of the user's folders of the
	product."

	self withFolders: #( 'Smalltalk\Samples\MVP\Notepad' )
		do: 
			[ self assert: ( ProductBuilder isUserPackage: ( Package manager packageNamed: 'Notepad' ) ).
			self deny: ( ProductBuilder isUserPackage: Object owningPackage ).
			self deny: ( ProductBuilder isUserPackage: ( Package manager packageNamed: 'Calculator' ) ) ]!

testSessionManagerClass
	"The booted image starts the application whose session manager the user's
	folders define, and the IDE without one. More than one is an error."

	| boot |
	boot := BootSessionManager basicNew.
	self withFolders: #( 'Smalltalk' ) do: [ self assert: boot sessionManagerClass identicalTo: DevelopmentSessionManager ].
	self withFolders: #( 'Smalltalk\Dolphin' 'Smalltalk\IDE' 'Smalltalk\Samples\MVP\Notepad' )
		do: [ self assert: boot sessionManagerClass identicalTo: ( Smalltalk at: #NotepadSessionManager ) ].
	self withFolders: #( 'Smalltalk\Samples\MVP' ) do: [ self should: [ boot sessionManagerClass ] raise: Error ]!

testUserFolders
	"The user's folders of the product are those that neither hold nor lie in
	the runtime or the IDE."

	self withFolders: #( 'Smalltalk' ) do: [ self assert: ProductBuilder userFolders isEmpty ].
	self withFolders: #( 'Smalltalk\Dolphin' 'Smalltalk\IDE\Tools' 'Smalltalk\Samples\MVP\Notepad' 'Z:\App' )
		do: 
			[ self assert: ProductBuilder userFolders asArray
				equals: { ( FileLocator installRelative localFileSpecFor: 'Smalltalk\Samples\MVP\Notepad\' ) asLowercase.
						'z:\app\' } ]!

withFolders: anArray do: aNiladicBlock
	"Private - Evaluate aNiladicBlock as if the image had been booted from the
	folders anArray."

	| folders skipsTests |
	folders := ProductBuilder folders.
	skipsTests := ProductBuilder skipsTests.
	ProductBuilder folders: anArray skipTests: skipsTests.
	aNiladicBlock ensure: [ ProductBuilder folders: folders skipTests: skipsTests ]! !

!ProductBuilderTest categoriesForMethods!
testBaseCategories!public!unit tests! !
testClasses!public!unit tests! !
testIsUserPackage!public!unit tests! !
testSessionManagerClass!public!unit tests! !
testUserFolders!public!unit tests! !
withFolders:do:!helpers!private! !
!

