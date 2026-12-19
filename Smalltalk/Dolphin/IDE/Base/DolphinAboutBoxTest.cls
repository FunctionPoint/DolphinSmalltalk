"Filed out from Dolphin Smalltalk"!

PresenterTest subclass: #DolphinAboutBoxTest
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

DolphinAboutBoxTest guid: ( GUID fromString: '{3611dc9a-1430-4dfb-8928-5f337c0eae41}' )!

DolphinAboutBoxTest comment: ''!

!DolphinAboutBoxTest categoriesForClass!Unclassified! !

!DolphinAboutBoxTest methodsFor!

classToTest
	^DolphinAboutBox!

testCopyright
	"One line for each copyright notice of the VM, then a blank line and the
	licence."

	self assert: ( presenter view viewNamed: 'copyright' ) text lines asArray
		equals: VMLibrary default versionInfo legalCopyrights asArray , { ''. DolphinAboutBox licenceNotice }!

testLicenceNotice
	self assert: ( DolphinAboutBox licenceNotice indexOfSubCollection: 'MIT licence' ) > 0!

testIsDefaultAboutBox
	self assert: Smalltalk developmentSystem aboutBoxClass identicalTo: DolphinAboutBox!

testLogo
	"The logo fills the logo view in one direction, and fits in the other."

	| logoView extent logoExtent |
	logoView := presenter view viewNamed: 'logo'.
	self assert: logoView isWindowVisible.
	extent := logoView clientExtent.
	logoExtent := logoView value extent.
	self assert: ( logoExtent x <= extent x and: [ logoExtent y <= extent y ] ).
	self assert: ( logoExtent x = extent x or: [ logoExtent y = extent y ] )!

testLogoFitting
	"The logo is scaled to fit, keeping its aspect ratio."

	| logo |
	logo := DolphinAboutBox logoFitting: 200 @ 400.
	self assert: logo extent equals: 200 @ 177.
	logo := DolphinAboutBox logoFitting: 400 @ 177.
	self assert: logo extent equals: 200 @ 177!

testOk
	"OK closes the dialog, which answers its subject, as #showModal does."

	| view |
	view := presenter view.
	presenter ok.
	self assert: presenter isConfirmed.
	self deny: view isOpen.
	self assert: presenter answer identicalTo: presenter subject.
	self assert: presenter subject class identicalTo: VersionInfo.
	presenter := nil!

testVersion
	self assert: ( presenter view viewNamed: 'version' ) text
		equals: SessionManager current versionString! !

!DolphinAboutBoxTest categoriesForMethods!
classToTest!constants!private! !
testCopyright!public!unit tests! !
testIsDefaultAboutBox!public!unit tests! !
testLicenceNotice!public!unit tests! !
testLogo!public!unit tests! !
testLogoFitting!public!unit tests! !
testOk!public!unit tests! !
testVersion!public!unit tests! !
!

