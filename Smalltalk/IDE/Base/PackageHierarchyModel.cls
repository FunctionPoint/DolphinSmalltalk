"Filed out from Dolphin Smalltalk"!

FolderHierarchyModel subclass: #PackageHierarchyModel
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

PackageHierarchyModel guid: ( GUID fromString: '{26dea10b-1bc7-477f-a6b8-ca9452ce3d3e}' )!

PackageHierarchyModel comment: 'PackageHierarchyModel is a <FolderHierarchyModel> specialized to represent the hierarchy of folders of installed packages. It holds only the folders of the installed packages and those above them, up to the roots (see <PackageFolder>).
'!

!PackageHierarchyModel categoriesForClass!MVP-Models! !

!PackageHierarchyModel methodsFor!

addPackage: aPackage 
	"Private - Add a the hierarchy of folders leading to the specified <Package> to the receiver."

	self addFolder: aPackage packageFolder!

buildTree
	"Private - Add the folders of the installed packages, and those above them up to the roots
	(PackageFolder>>parent)."

	self noEventsDo: [ Package manager packages do: [ :each | self addPackage: each ] ].
	self refreshTree: nil!

folderClass
	^PackageFolder!

initialize
	super initialize.
	Package manager 
		when: #loadedChanged
		send: #refresh
		to: self.
	"self noEventsDo: ["self buildTree"]"!

refresh
	"Private - Clear the receiver's existing contents and rebuild from the currently installed set
	of <Package>s."

	self reset.
	self buildTree! !

!PackageHierarchyModel categoriesForMethods!
addPackage:!adding!private! !
buildTree!private!updating! !
folderClass!constants!private! !
initialize!initializing!public! !
refresh!private!updating! !
!

