"Filed out from Dolphin Smalltalk"!

Folder subclass: #PackageFolder
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

PackageFolder guid: ( GUID fromString: '{78425858-c3b5-4314-847a-772ff5268a84}' )!

PackageFolder comment: 'PackageFolder is a <Folder> in the hierarchy of the folders of installed packages (PackageHierarchyModel), with paths relative to the installation folder. The roots of the hierarchy are the folders at the top of the installation folder, such as Smalltalk, the installation folder itself ($), which holds only the packages that lie directly in it, and the volumes of packages outside the installation folder.'!

!PackageFolder categoriesForClass!MVP-Models! !

!PackageFolder methodsFor!

icon
	"Answer an <Icon> to use when representing the receiver"

	^self isDolphinFolder 
		ifTrue: [ Icon fromId: 'DOLPHINPACKAGEFOLDER.ICO' ]
		ifFalse: [ super icon ]!

isDolphinFolder
	"Private - Answer true if the receiver represents a Dolphin base system package folder"

	^self canonicalPath beginsWith: self class dolphinRootPathname!

parent
	"Answer a <PackageFolder> representing the receiver's parent, or nil if it is a root: a folder
	at the top of the installation folder, the installation folder itself, or a volume."

	^super parent ifNotNil: [ :folder | folder pathname isEmpty ifFalse: [ folder ] ]!

rootName
	"Private - Answer the name to use for the folder at the root of the current image hierarchy"

	^'$'! !

!PackageFolder categoriesForMethods!
icon!constants!public! !
isDolphinFolder!private!testing! !
parent!accessing!public! !
rootName!constants!private! !
!

!PackageFolder class methodsFor!

dolphinRoot
	"Answer an instance of the receiver representing the current dolphin package hierarchy"

	^self pathname: self dolphinRootPathname!

dolphinRootPathname
	"The root of the Dolphin package source tree, relative to the installation folder"

	^'smalltalk\'!

forPackage: aPackage 
	"Answer an instance of the receiver for the folder of aPackage"

	^self pathname: aPackage packageFolder! !

!PackageFolder class categoriesForMethods!
dolphinRoot!instance creation!public! !
dolphinRootPathname!constants!instance creation!public! !
forPackage:!instance creation!public! !
!

