"Filed out from Dolphin Smalltalk"!

Object subclass: #DolphinProduct
	instanceVariableNames: 'versionMask'
	classVariableNames: 'Current'
	poolDictionaries: ''
	classInstanceVariableNames: ''!

DolphinProduct guid: ( GUID fromString: '{0bcc007b-10ed-40ce-940e-83882e2f70d8}' )!

DolphinProduct comment: 'DolphinProduct describes the Dolphin Smalltalk product: its name and version, and the packages that it contains: every package in the folders from which the image is booted and their subfolders (ProductBuilder class>>folders). The boot script (Image\Bootstrap.st) uses it to load those packages into the product image.'!

!DolphinProduct categoriesForClass!System-Support! !

!DolphinProduct methodsFor!

allPackages
	"Answer an <OrderedCollection> of Packages associated with the receiver. This includes
	all of the prerequisite packages that are required by the named packages
	of the receiver"

	| set |
	set := IdentitySet new.
	self packages do: [ :each | each addAllPrerequisitesTo: set ].
	^set asOrderedCollection.!

basicLoad
	"Private - Loads the required packages into the image for the receiver, in one pass from
	the sources that the VM reads. Does not remove any packages that should not be present"

	self installProductDetails.
	ProductBuilder build.
	Smalltalk developmentSystem beNotChanged!

beCurrent
	"Sets the singleton instance which represents the current product of this image
	to the receiver"

	Current := self!

build
	self loadShrinkAndCompress.
	self installSystemFolderOptions

!

calcSystemFolderExtentFor: aPoint 
	"Answer a system folder extent that will yield the specified extent for the folder list
	view. Makes a reasonable attempt to be independent of the OS and theme (should work on XP
	and Vista)."

	| toolbarHeight metrics systemMetricsClass |

	systemMetricsClass := Smalltalk at:  #SystemMetrics ifAbsent: [
		^aPoint + ( 20 @ 85 ) ].

	metrics := systemMetricsClass current.
	toolbarHeight := 26.
	^aPoint + ( 0 @ ( toolbarHeight + metrics menuBarHeight + metrics nonClientMetrics iCaptionHeight ) ) 
		+ ( metrics sizingFrameExtent * 2 )!

contents
	"Answer an <OrderedCollection> of the paths of the packages in the product image, relative to the
	installation folder, in the order in which they are loaded: every package in the folders of the product."

	^BootSessionManager productPackagePaths!

defaultSystemFolderColor
	"Private - Reference Color indirectly to eliminate hard dependency on Dolphin MVP Base.
	This method will only be called if SmalltalkSystemShell is loaded, in which case Color will be as well."

	^( Smalltalk at: #Color )
		r: 41
		g: 124
		b: 182.!

defaultSystemFolderExtent
	^865 @ 370!

displayOn: aStream
	"Append a textual representation of the receiver to the <puttableStream> argument
	as a user might want to see it."

	aStream
		display: self fullName;
		space;
		display: self version!

foldLiterals
	Class foldLiteralStrings!

fullName
	"Answer the full product name associated with the receiver"

	^'Dolphin Smalltalk'!

installProductDetails
	"Private - Informs the development system of the details of the receiver" 

	SessionManager current productDetails: self productDetails
!

installProductSounds
	"Private - Installs the sounds scheme for the receiver" 

	Sound clearRegistry.!

installSystemFolderOptions
	Smalltalk at: #SmalltalkSystemShell
		ifPresent: [ :systemFolder | self installSystemFolderOptions: systemFolder ]!

installSystemFolderOptions: systemFolder
	systemFolder
		defaultExtent: ( self calcSystemFolderExtentFor: self defaultSystemFolderExtent );
		backcolor: self defaultSystemFolderColor!

load
	"Loads the required packages into the image for the receiver. Does not remove any
	packages that should not be present"

	self basicLoad.
	SessionManager current saveImage
!

loadAndShrink
	"Loads the required packages into the image for the receiver. Also shrinks the image
	to remove packages that should not be present but does not compress the sources or save the image."

	self
		basicLoad;
		removeUnlistedPackages!

loadShrinkAndCompress
	"Loads the required packages into the image for the receiver. Also shrinks the image
	to remove packages that should not be present. Finishes up with a compress sources."

	self
		basicLoad;
		shrink.
	SourceManager default compressSources!

majorVersion
	"Answer the receiver's major version <Integer>"

	^versionMask >> 4!

minorVersion
	"Answer the receiver's minor version <Integer>"

	^versionMask bitAnd: 16r0F!

name
	"Answer the product name associated with the receiver"

	^self class productName!

packageNames
	"Answer the list of package names associated with the receiver"

	^self contents collect: [ :each | File splitStemFrom: each ]!

packages
	"Answer the list of package associated with the receiver"

	^( self packageNames collect: [ :each | Package manager packageNamed: each ] )
!

preShrink
	"Private - Perform any pre-shrinkage actions"!

printOn: aStream
	"Append a textual representation of the receiver to the <puttableStream> argument
	as a developer might want to see it."

	aStream 
		basicPrint: self;
		nextPut: $(;
		print: self name;
		nextPut: $,;
		print: self version;
		nextPut: $)!

productDetails
	"Answers the product details for the receiver"

	| array |
	array := VMLibrary default defaultProductDetails.
	8 < array size ifTrue: [ array := ( array , ( Array new: 8 ) ) copyFrom: 1 to: 8 ].
	^array
		at: 1 put: self fullName;
		at: 2 put: self name;
		at: 3 put: self version;
		at: 6 put: self shortProductName;
		at: 7 put: nil;
		at: 8 put: nil;
		yourself!

removeUnlistedPackages
	"Private - Removes the non-required packages from the image for the receiver. "

	| unwanted |
	unwanted := Package manager packages difference: self packages.
	unwanted do: [ :each | self uninstallPackage: each ]!

resizeSymbolTable
	Symbol resizeTable	"Resize the symbol table to suit the size of the development product."!

shortProductName
	"Answer the abbreviated product name"
	
	^self class shortProductName!

shrink
	"Removes the non-required packages from the image for the receiver. "

	self preShrink.
	self warnOfUnlistedContent.
	self removeUnlistedPackages.
	self shrinkEventsRegister.
	self shrinkHashedCollections.
	self foldLiterals.
	"Resize the symbol table to suit the size of the development product."
	self resizeSymbolTable!

shrinkEventsRegister
	Object._EventsRegister keys do: [ :each | each setEvents: each getEvents shrink ]!

shrinkHashedCollections
	Set primAllSubinstances do: [ :each | each shrink ]!

uninstallPackage: each 
	^each uninstall!

unlistedContentException
	^Error!

unlistedPrerequisites
	| all listed |
	all := self allPackages.
	listed := self packages.
	^all difference: listed!

version
	"Answer the receiver's version <Float>"

	^( self majorVersion + ( self minorVersion / 10 ) ) asFloat!

versionMask
	"Private - Answer the receiver's version mask"

	^versionMask!

versionMask: anInteger
	"Private - Initialise the receiver from anInteger version mask"

	versionMask := anInteger!

warnOfUnlistedContent
	| unlistedContent |
	unlistedContent := self unlistedPrerequisites.
	unlistedContent isEmpty 
		ifFalse: 
			[ self unlistedContentException 
				signal: 'The deployed image will include the following unlisted pre-requisite packages: ' 
						, unlistedContent displayString ]! !

!DolphinProduct categoriesForMethods!
allPackages!accessing!public! !
basicLoad!operations!private! !
beCurrent!operations!public! !
build!operations!private! !
calcSystemFolderExtentFor:!helpers!private! !
contents!accessing!public! !
defaultSystemFolderColor!constants!private! !
defaultSystemFolderExtent!constants!private! !
displayOn:!printing!public! !
foldLiterals!private! !
fullName!accessing!public! !
installProductDetails!operations!private! !
installProductSounds!operations!private! !
installSystemFolderOptions!operations!private! !
installSystemFolderOptions:!private! !
load!operations!public! !
loadAndShrink!operations!public! !
loadShrinkAndCompress!operations!public! !
majorVersion!accessing!public! !
minorVersion!accessing!public! !
name!accessing!public! !
packageNames!accessing!public! !
packages!accessing!public! !
preShrink!private! !
printOn:!printing!public! !
productDetails!accessing!public! !
removeUnlistedPackages!operations!private! !
resizeSymbolTable!operations!public! !
shortProductName!accessing!public! !
shrink!operations!public! !
shrinkEventsRegister!operations!private! !
shrinkHashedCollections!operations!private! !
uninstallPackage:!operations!private! !
unlistedContentException!operations!public! !
unlistedPrerequisites!public! !
version!accessing!public! !
versionMask!accessing!private! !
versionMask:!accessing!initializing!private! !
warnOfUnlistedContent!operations!private! !
!

!DolphinProduct class methodsFor!

build
	"Build the product image from the packages of an instance of the receiver"

	self new build!

current
	"Answer the singleton instance which represents the current product of this image"

	^Current!

icon
	"Answers an Icon that can be used to represent this class"

	^Smalltalk developmentSystem icon!

loadAndShrink
	"Makes the image an instance of the receiver"

	self new loadAndShrink!

new
	"Answers an instance of the receiver for this version of Dolphin"

	^self version: SessionManager current productVersion
!

productName
	"Answer the product name"
	
	^'Dolphin Smalltalk'!

release
	"Release an instance of the receiver"

	self new release!

shortProductName
	"Answer the abbreviated product name"
	
	^'Dolphin'!

version: version
	"Answers an instance of the receiver  with <Float> version"

	| versionMask |
	versionMask := ( version floor << 4 ) |  ( version fractionPart * 10 ) asInteger.
	^self versionMask: versionMask
!

versionMask: versionMask 
	"Private - Answers an instance of the receiver with <Integer> versionMask"

	^( super new )
		versionMask: versionMask;
		yourself! !

!DolphinProduct class categoriesForMethods!
build!operations!public! !
current!accessing!public! !
icon!constants!public! !
loadAndShrink!operations!public! !
new!instance creation!public! !
productName!accessing!public! !
release!operations!public! !
shortProductName!accessing!public! !
version:!instance creation!public! !
versionMask:!instance creation!private! !
!

