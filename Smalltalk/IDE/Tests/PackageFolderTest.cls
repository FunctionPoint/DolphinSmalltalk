"Filed out from Dolphin Smalltalk"!

FolderTest subclass: #PackageFolderTest
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

PackageFolderTest guid: ( GUID fromString: '{3a14afc2-659e-4b7b-af2f-dc8631af7128}' )!

PackageFolderTest comment: ''!

!PackageFolderTest categoriesForClass!Unclassified! !

!PackageFolderTest methodsFor!

folderClass
	^PackageFolder!

rootFolder
	^'$'!

testForPackage
	| dolphin dolphinPackage dolphinPackageFolder |
	dolphinPackage := Object owningPackage.
	dolphinPackageFolder := dolphinPackage packageFolder.
	dolphin := self folderClass forPackage: dolphinPackage.
	self assert: dolphin name equals: 'Base'.
	self assert: dolphin folderName equals: '$\' , dolphinPackageFolder!

testParentOfTopLevelFolder
	"The folders at the top of the installation folder are roots, as is the installation folder itself"

	| top |
	top := self folderClass pathname: 'Smalltalk\'.
	self assertIsNil: top parent.
	self assert: ( self folderClass pathname: 'Smalltalk\Dolphin\' ) parent equals: top.
	self assertIsNil: ( self folderClass pathname: '' ) parent!

testRoots
	"The roots of the hierarchy of package folders are the top folders of the installed packages: the
	installation folder ($) is one only if a package lies directly in it."

	| model expected |
	model := PackageHierarchyModel new.
	
	[ model refresh.
	expected := ( Package manager packages collect: 
					[ :each |
					| folder |
					folder := self folderClass forPackage: each.
					[ folder parent notNil ] whileTrue: [ folder := folder parent ].
					folder ] ) asSet.
	self assert: model roots asSet equals: expected.
	self assert: ( expected includes: ( self folderClass pathname: 'Smalltalk\' ) ).
	self assert: ( expected includes: self folderClass root )
		equals: ( Package manager packages anySatisfy: [ :each | each packageFolder isEmpty ] ) ]
			ensure: [ Package manager removeEventsTriggeredFor: model ]! !

!PackageFolderTest categoriesForMethods!
folderClass!constants!private! !
rootFolder!public!unit tests! !
testForPackage!public!unit tests! !
testParentOfTopLevelFolder!public!unit tests! !
testRoots!public!unit tests! !
!

