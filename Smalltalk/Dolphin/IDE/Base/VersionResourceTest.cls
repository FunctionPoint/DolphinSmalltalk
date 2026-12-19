"Filed out from Dolphin Smalltalk"!

DolphinTest subclass: #VersionResourceTest
	instanceVariableNames: 'updatePath sourceModule sourceSize sourceBytes'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

VersionResourceTest guid: ( GUID fromString: '{a475b032-cef9-4aa6-affe-32b7dc1c4640}' )!

VersionResourceTest comment: ''!

!VersionResourceTest categoriesForClass!Unclassified! !

!VersionResourceTest methodsFor!

assertResource: res atVersion: newVersion
	self assert: res fileVersion equals: newVersion.
	self assert: res fixedInfo fileVersionString equals: newVersion.
	self assert: res productVersion equals: newVersion.
	self assert: res fixedInfo productVersionString equals: newVersion.
	res stringTables do: 
			[ :each |
			self assert: ( each at: 'FileVersion' ) equals: newVersion.
			self assert: ( each at: 'ProductVersion' ) equals: newVersion ]!

assertVersionResource: versionResource equalTo: versionResource2
	| newStrings |
	self assert: versionResource languageId equals: versionResource2 languageId.
	newStrings := versionResource2 stringTables.
	self assert: ( newStrings keys noDifference: versionResource stringTables keys ).
	newStrings values with: versionResource stringTables values
		do: [ :eachTable1 :eachTable2 | self assert: ( eachTable1 associations noDifference: eachTable2 associations ) ].
	self assert: versionResource pack equals: versionResource2 pack!

modifyVersionResource: versionResource
	( versionResource stringTables values first )
		at: 'FileDescription' put: 'A test version resource file description';
		at: 'Product Name' put: 'Dolphin SUnit Tests'!

setUp
	| pVer header |
	updatePath := File temporaryFilename.
	File copy: self sourcePath to: updatePath.
	sourceModule := ExternalLibrary open: self sourcePath.
	pVer := VersionResource getVersionResourceOfModule: sourceModule.
	header := VS_VERSION_INFO_HEADER fromAddress: pVer.
	sourceSize := header wLength.
	sourceBytes := pVer copyFrom: 1 to: sourceSize!

sourcePath
	"Any executable with a version resource will do. Dolphin.exe is the only executable built from this source tree, and it is in the same folder as the VM DLL (bin), not in the installation directory."

	^File composePath: ( File splitPathFrom: VMLibrary default fileName ) subPath: 'Dolphin.exe'!

tearDown
	sourceModule close.
	File delete: updatePath!

testLegalCopyrights
	"The version resource holds the copyright notices on one line, separated
	by semicolons: VersionInfo answers them one by one."

	| info notices stream |
	info := VersionInfo forPath: self sourcePath.
	notices := info legalCopyrights.
	self assert: notices size equals: 2.
	self assert: ( notices first beginsWith: 'Copyright © Object Arts Ltd' ).
	notices do: 
			[ :each |
			self deny: each isEmpty.
			self assert: each trimBlanks equals: each ].
	stream := String writeStream.
	notices do: [ :each | stream nextPutAll: each ] separatedBy: [ stream nextPutAll: '; ' ].
	self assert: stream contents equals: info legalCopyright!

testRoundTripUnpackPack
	| packedBytes repackedBytes versionResource versionResource2 |
	versionResource := VersionResource new unpack: sourceBytes yourAddress.
	packedBytes := versionResource pack.
	self assert: sourceBytes equals: packedBytes.
	self modifyVersionResource: versionResource.
	packedBytes := versionResource pack.
	versionResource2 := VersionResource new unpack: packedBytes yourAddress.
	repackedBytes := versionResource2 pack.
	self assert: packedBytes equals: repackedBytes.
	self assertVersionResource: versionResource equalTo: versionResource2!

testRoundTripUpdate
	| versionResource versionResource2 |
	versionResource := VersionResource new unpack: sourceBytes yourAddress.
	versionResource updateFile: updatePath.
	versionResource2 := VersionResource forPath: updatePath.
	self assert: sourceBytes equals: versionResource2 pack.
	self assertVersionResource: versionResource2 equalTo: versionResource.
	self modifyVersionResource: versionResource.
	versionResource updateFile: updatePath.
	versionResource2 := VersionResource forPath: updatePath.
	self assertVersionResource: versionResource2 equalTo: versionResource!

testVersionStrings
	"Test minor version incrementer"

	| res originalProductVersion newVersion |
	#'1598'.
	res := VersionResource forPath: updatePath.
	self assert: res fileVersion equals: res fixedInfo fileVersionString.
	originalProductVersion := res productVersion.
	self deny: originalProductVersion isEmpty.
	newVersion := '101.202.303.404'.
	res fileVersion: newVersion.
	self assert: res fileVersion equals: newVersion.
	self assert: res fixedInfo fileVersionString equals: newVersion.
	"Changing the file version must leave the product version alone"
	self assert: res productVersion equals: originalProductVersion.
	res productVersion: newVersion.
	self assertResource: res atVersion: newVersion.
	res bumpProductVersion.
	self assertResource: res atVersion: '101.202.304.404'! !

!VersionResourceTest categoriesForMethods!
assertResource:atVersion:!public!unit tests! !
assertVersionResource:equalTo:!private!unit tests! !
modifyVersionResource:!public!unit tests! !
setUp!private!Running! !
sourcePath!constants!private! !
tearDown!private!Running! !
testLegalCopyrights!public!unit tests! !
testRoundTripUnpackPack!public!unit tests! !
testRoundTripUpdate!public!unit tests! !
testVersionStrings!public!unit tests! !
!

