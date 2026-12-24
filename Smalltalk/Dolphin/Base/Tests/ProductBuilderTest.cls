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
							self assert: ( behavior conformsToProtocol: ( protocol at: 1 ) asSymbol ) ] ] ]! !

!ProductBuilderTest categoriesForMethods!
testBaseCategories!public!unit tests! !
testClasses!public!unit tests! !
!

