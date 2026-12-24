"Filed out from Dolphin Smalltalk"!

DolphinTest subclass: #PackageTest
	instanceVariableNames: 'loadedPackages checkTimestamps defaultPackage'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

PackageTest guid: ( GUID fromString: '{0bcde90d-a936-43ee-9e4a-2bdec39abf2a}' )!

PackageTest comment: ''!

!PackageTest categoriesForClass!Unclassified! !

!PackageTest methodsFor!

behaviorFromName: aSymbol
	^PackageManager current systemPackage behaviorFromName: aSymbol
		ifAbsent: [ self fail: '<1p> is undefined' << aSymbol ]!

assertPreDolphin7PackageRefused: aString
	| error |
	error := [ Package manager install: aString.
			nil ] on: Error do: [ :ex | ex return: ex ].
	self assertNotNil: error.
	self assert: error description
		equals: 'The package file <1s> was saved by a version of Dolphin older than 7 and can''t be loaded'
				<< aString.
	self deny: ( Package manager includesPackageNamed: ( File splitStemFrom: aString ) )!

checkNoTestPackageContents
	| scribbleClass |
	self deny: ( Smalltalk includesKey: #ScribbleTest ).
	scribbleClass := Smalltalk at: #Scribble.
	self assertIsNil: ( scribbleClass compiledMethodAt: #looseA ifAbsent: [] ).
	self assertIsNil: ( scribbleClass compiledMethodAt: #looseC ifAbsent: [] ).
	self assertIsNil: ( scribbleClass class compiledMethodAt: #resource_Scribble_test ifAbsent: [] )!

checkTestPackageContents
	| scribbleTestPackage scribbleTestClass scribbleTest scribbleTestResourceMethod scribbleTestDefaultViewId scribbleTestViewId scribbleClass resourceIds |
	scribbleTestPackage := loadedPackages first.
	self assert: ( scribbleTestPackage name beginsWith: 'ScribbleTest' ).
	scribbleTestPackage name = 'ScribbleTest20'
		ifTrue: 
			[ self assert: ( scribbleTestPackage instVarNamed: 'scripts' )
				equals: ( IdentityDictionary withAll: {
								#preinstall
									-> 'Transcript nextPutAll: ''A blast from the Dolphin 2.0 past is about to arrive''; cr'
							} ) ]
		ifFalse: [ self assertIsNil: ( scribbleTestPackage instVarNamed: 'scripts' ) ].
	self verifyPackageElementNamesAreAbsolute: scribbleTestPackage.
	scribbleTestClass := Smalltalk at: #ScribbleTest.
	self assert: ( scribbleTestPackage classes identityIncludes: scribbleTestClass ).
	scribbleTestResourceMethod := scribbleTestClass class
				compiledMethodAt: #resource_Default_scribble_test_view.
	self assert: scribbleTestResourceMethod owningPackage equals: scribbleTestPackage.
	scribbleClass := Smalltalk at: #Scribble.
	self assert: ( scribbleClass compiledMethodAt: #looseA ) owningPackage equals: scribbleTestPackage.
	self assert: ( scribbleClass compiledMethodAt: #looseC ) owningPackage equals: scribbleTestPackage.
	self assert: ( scribbleClass class compiledMethodAt: #resource_Scribble_test ) owningPackage
		equals: scribbleTestPackage.
	resourceIds := scribbleTestPackage allResourceIdentifiers.
	self assert: resourceIds size equals: 2.
	scribbleTestDefaultViewId := ResourceIdentifier class: scribbleTestClass
				name: 'Default scribble test view'.
	self assert: ( resourceIds includes: scribbleTestDefaultViewId ).
	self assert: scribbleTestDefaultViewId owningPackage equals: scribbleTestPackage.
	scribbleTestViewId := ResourceIdentifier class: scribbleClass name: 'Scribble test'.
	self assert: ( resourceIds includes: scribbleTestViewId ).
	self assert: scribbleTestViewId owningPackage equals: scribbleTestPackage.
	
	[ scribbleTest := scribbleTestClass show.
	self assert: scribbleTest a equals: 'A' ]
			ensure: [ scribbleTest view topView destroy ]!

fileNamesIn: aString
	| names |
	names := SortedCollection new.
	File forAll: '*' in: aString do: [ :each | each isDirectory ifFalse: [ names add: each fileName ] ].
	^names asArray!

loadAndTestPackage: aString
	| notifications |
	self checkNoTestPackageContents.
	notifications := self loadTestPackage: aString.
	self checkTestPackageContents.
	^notifications!

loadTestAndUninstallPackage: aString
	| notifications |
	notifications := self loadAndTestPackage: aString.
	self assert: loadedPackages first paxVersion equals: 1.
	self uninstallTestPackages.
	self checkNoTestPackageContents.
	^notifications!

loadTestPackage: aString
	| notifications packageFilename |
	packageFilename := self resourceFilename: aString.
	notifications := OrderedCollection new.
	loadedPackages := [ Package manager install: packageFilename ] on: Notification
				do: 
					[ :ex |
					"Ignore package loading notification"
					notifications add: ex.
					ex resume ].
	self assert: notifications size > 0.
	^notifications!

paxHeaderOf: aPackage
	"Private - Answer the part of the package file of aPackage that describes the
	package itself, from its name to its comment."

	| stream |
	stream := String writeStream.
	aPackage savePAXPackageOn: stream.
	^stream contents!

setUp
	| var |
	var := Package classPool associationAt: 'CheckTimestamps'.
	checkTimestamps := var value.
	var value: true.
	defaultPackage := PackageManager current defaultPackage!

tearDown
	| scribbleClass |
	Package classPool at: 'CheckTimestamps' put: checkTimestamps.
	self uninstallTestPackages.
	"Manually remove the test components in case the uninstall failed or the test package didn't load correctly."
	Smalltalk at: #ScribbleTest ifPresent: [ :class | class removeFromSystem ].
	Smalltalk at: #BootTestClass ifPresent: [ :class | class removeFromSystem ].
	scribbleClass := Smalltalk at: #Scribble.
	#( #looseA #looseC ) do: [ :each | scribbleClass removeSelector: each ifAbsent: [] ].
	#( #resource_Scribble_test ) do: [ :each | scribbleClass class removeSelector: each ifAbsent: [] ].
	Object removeSelector: #scribble ifAbsent: [].
	PackageManager current defaultPackage: defaultPackage.
	super tearDown!

testBehaviorFromName
	"Regression test for fix of bug handling class names containing non-ASCII characters. Note that such names are not syntactically valid in ANSI Smalltalk syntax, but they can easily be generated programmatically, and in future we may want to modernise the syntax to allow these."

	| subject |
	subject := ( ClassBuilder forAnonymousSubclassOf: Package ) createNewClass new.
	subject class compile: 'classFromName: aString ifAbsent: aBlock ^aString = ''Camión'''.
	self assert: ( subject behaviorFromName: 'Camión class' ifAbsent: [] ) equals: true class!

testBootClass
	"Loading a package runs the class-side #initialize methods of its classes, then
	the #boot of its boot class, which the package file names."

	| package bootTestClass |
	self loadTestPackage: 'BootTest\BootTest.pax'.
	package := loadedPackages detect: [ :each | each name = 'BootTest' ].
	self assert: package bootClassName identicalTo: #BootTestClass.
	bootTestClass := Smalltalk at: #BootTestClass.
	self assert: package bootClass identicalTo: bootTestClass.
	self assert: bootTestClass log asArray equals: #( #initialize #boot ).
	"The boot of an image built in one pass initializes its packages the same way."
	BootSessionManager bootPackages: { package }.
	self assert: bootTestClass log asArray equals: #( #initialize #boot ).
	self assert: ( ( self paxHeaderOf: package ) indexOfSubCollection: 'bootClassName: #BootTestClass;' ) > 0.
	package bootClassName: nil.
	self assertIsNil: package bootClass.
	self assert: ( ( self paxHeaderOf: package ) indexOfSubCollection: 'bootClassName:' ) equals: 0!

testLoad60Pax
	| notifications scribble6pax |
	scribble6pax := 'ScribbleTestPackages\6.0\ScribbleTest6.pax'.
	notifications := self loadTestAndUninstallPackage: scribble6pax.
	self assert: notifications single description
		equals: 'Loading source package ''ScribbleTest6'' from: <1d>'
				<< ( self resourceFilename: scribble6pax )!

testLoad70Pax
	"Test loading of D7 package in version 1 pax format."

	| scribbleTestPackage aliasName binaryVariableName sourceVariableName testPool poolConst testPackagePath method notifications |
	testPackagePath := 'ScribbleTestPackages\7.0\ScribbleTest7.pax'.
	notifications := self loadAndTestPackage: testPackagePath.
	self assert: notifications single description
		equals: 'Loading source package ''ScribbleTest7'' from: <1d>'
				<< ( self resourceFilename: testPackagePath ).
	scribbleTestPackage := loadedPackages first.
	self assert: scribbleTestPackage paxVersion equals: 1.
	aliasName := #AliasToScribbleTest.
	self assert: scribbleTestPackage globalAliases asArray equals: {aliasName}.
	self assert: ( Smalltalk at: aliasName ) identicalTo: ( Smalltalk at: #ScribbleTest ).
	self assert: ( scribbleTestPackage manager packageOfGlobalNamed: aliasName )
		identicalTo: scribbleTestPackage.
	binaryVariableName := #ScribbleTestBinaryGlobal.
	self assert: scribbleTestPackage binaryGlobalNames asArray equals: {binaryVariableName}.
	self assert: ( scribbleTestPackage manager packageOfGlobalNamed: binaryVariableName )
		identicalTo: scribbleTestPackage.
	self assert: ( Smalltalk at: binaryVariableName ) equals: #( 'Scribble' ).
	self assert: scribbleTestPackage sourceGlobalNames asArray equals: #( ScribbleTestSourceGlobal ).
	sourceVariableName := #ScribbleTestSourceGlobal.
	"We should still find the class binding among the packaged variables"
	self assert: ( scribbleTestPackage manager packageOfGlobalNamed: sourceVariableName )
		identicalTo: scribbleTestPackage.
	testPool := Smalltalk at: sourceVariableName.
	self assert: testPool isKindOf: PoolConstantsDictionary.
	poolConst := testPool bindingFor: 'ConstantString'.
	self assert: poolConst isImmutable.
	self assert: poolConst value equals: 'abc'.
	self assert: ( ( Smalltalk at: #ScribbleTest ) >> #string ) literals first equals: poolConst.
	self assert: ( Smalltalk at: #ScribbleTest ) new string equals: 'abc'.
	method := Object >> #scribble.
	self assert: method owningPackage identicalTo: scribbleTestPackage.
	self assert: ( method value: Object new withArguments: #() ) identicalTo: ( Smalltalk at: #Scribble ).

	"In Dolphin 8 we can re-save the package, but not in 7, so that's all folks."

	self uninstallTestPackages.
	self checkNoTestPackageContents!

testLoadPacRefused
	"Single-file .pac packages are refused, whether or not there is such a file."

	| pacName error |
	pacName := self resourceFilename: 'SingleFileTest.pac'.
	error := [ Package manager install: pacName.
			nil ] on: Error do: [ :ex | ex return: ex ].
	self assertNotNil: error.
	self assert: error description
		equals: 'The package file <1s> is a single-file (.pac) package, which can''t be loaded. Only multi-file (.pax) packages are supported.'
				<< pacName.
	self deny: ( Package manager includesPackageNamed: 'SingleFileTest' )!

testLoadPreDolphin7Pax
	"Packages in PAX format version 0 (from Dolphin versions before 6) are refused."

	| paxName |
	paxName := self resourceFilename: 'PaxVersion0Test.pax'.
	( FileStream write: paxName )
		nextPutAll: '| package |
package := Package name: ''PaxVersion0Test''.
package paxVersion: 0;
	basicComment: ''''.

package!!
';
		close.
	[ self assertPreDolphin7PackageRefused: paxName ] ensure: [ File delete: paxName ]!

testLoadedPackagesAreWellFormed
	Package manager packages do: 
			[ :each |
			self verifyPackageElementNamesAreAbsolute: each.
			self verifyPackageElementsExist: each ]!

testLooseResourceIdentifiers
	| all loose notLoose |
	loose := Package manager looseResourceIdentifiers.
	self assert: ( loose allSatisfy: [ :each | each owningClass owningPackage ~= each owningPackage ] ).
	all := Smalltalk developmentSystem allResourceIdentifiers.
	self assert: ( loose difference: all ) isEmpty.
	notLoose := all difference: loose.
	self assert: ( notLoose allSatisfy: [ :each | each owningClass owningPackage = each owningPackage ] )!

testPackageFileNamesArePax
	| wrong subject |
	wrong := Package manager packages
				reject: [ :each | ( File splitExtensionFrom: each packageFileName ) sameAs: 'pax' ].
	self assert: ( wrong collect: [ :each | each name ] ) asArray equals: #().
	subject := Package name: 'Resources\Tests\Something.pac'.
	self assert: subject packagePathname equals: 'Resources\Tests\Something.pax'.
	self assert: subject name equals: 'Something'.
	self assert: subject fileOutName equals: subject packageFileName!

testPropertyManager
	self verifyPropertyManagerOf: Package new!

testSaveAndReload
	"A new package is saved as a .pax file with a file for each class, also when it is saved
	under another name, and can be loaded again."

	| folder package loose notifications |
	folder := File composePath: File tempPath subPath: 'PackageTest' , GUID newUnique asString.
	
	[ package := Package manager newPackage: ( File composePath: folder subPath: 'PackageTestA.pax' ).
	( Object
		subclass: #ScribbleTest
		instanceVariableNames: ''
		classVariableNames: ''
		poolDictionaries: ''
		classInstanceVariableNames: '' ) owningPackage: package.
	( Smalltalk at: #ScribbleTest ) compile: 'answer ^42'.
	loose := Object compile: 'scribble ^#loose'.
	loose owningPackage: package.
	self assert: package save.
	self deny: package isChanged.
	self assert: ( self fileNamesIn: folder ) equals: #( 'PackageTestA.pax' 'ScribbleTest.cls' ).
	"Nothing has changed, but there are no files in the new folder yet"
	package saveAs: ( File composePath: folder subPath: 'New\PackageTestB.pax' ).
	self assert: ( self fileNamesIn: ( File composePath: folder subPath: 'New' ) )
		equals: #( 'PackageTestB.pax' 'ScribbleTest.cls' ).
	"Likewise for a rename followed by saving the changes only"
	Package manager renamePackage: package
		to: ( File composePath: folder subPath: 'Other\PackageTestC.pax' ).
	package saveChanges.
	self assert: ( self fileNamesIn: ( File composePath: folder subPath: 'Other' ) )
		equals: #( 'PackageTestC.pax' 'ScribbleTest.cls' ).
	Package manager uninstall: package.
	self deny: ( Smalltalk includesKey: #ScribbleTest ).
	notifications := OrderedCollection new.
	loadedPackages := [ Package manager
				install: ( File composePath: folder subPath: 'New\PackageTestB' ) ] on: Notification
				do: 
					[ :ex |
					notifications add: ex.
					ex resume ].
	package := loadedPackages single.
	self assert: package name equals: 'PackageTestB'.
	self assert: ( Smalltalk at: #ScribbleTest ) new answer equals: 42.
	self assert: ( Smalltalk at: #ScribbleTest ) owningPackage identicalTo: package.
	self assert: Object new scribble equals: #loose.
	self deny: package isChanged.
	self deny: package isRenegade ] ensure: [
		Package manager packages do: 
				[ :each |
				( each name beginsWith: 'PackageTest' )
					ifTrue: 
						[ loadedPackages := nil.
						Package manager uninstall: each ] ].
		( File exists: folder ) ifTrue: [ File deleteDirectory: folder ] ]!

testTimestampInitialized
	self assert: Package new timestamp asInteger equals: 0!

uninstallTestPackages
	loadedPackages notNil
		ifTrue: 
			[ loadedPackages do: [ :each | Package manager basicUninstall: each ].
			loadedPackages := nil ]!

verifyAbsoluteExistingClass: aSymbol
	self behaviorFromName: aSymbol!

verifyAbsoluteExistingName: aSymbol
	self assert: ( Smalltalk includesKey: aSymbol )!

verifyAbsoluteSmalltalkBindingReference: aBindingReference
	self assert: aBindingReference path size equals: 2.
	^self assert: aBindingReference path first equals: 'Smalltalk'!

verifyPackageElementNamesAreAbsolute: aPackage
	aPackage methodNames do: [ :each | self verifyAbsoluteExistingClass: each key ].
	aPackage classNames do: [ :each | self verifyAbsoluteExistingClass: each ].
	aPackage globalNames do: [ :each | self verifyAbsoluteExistingName: each ].
	aPackage untracedGlobals do: [ :each | self verifyAbsoluteExistingName: each ]!

verifyPackageElementsExist: aPackage
	aPackage classNames do: 
			[ :each |
			| class |
			class := Smalltalk at: each.
			self assert: class notNil.
			self assert: class owningPackage identicalTo: aPackage ].
	aPackage methodNames do: 
			[ :each |
			| method |
			method := ( self behaviorFromName: each key ) >> each value.
			self assert: method notNil.
			self assert: method owningPackage identicalTo: aPackage ].
	aPackage globalNames do: [ :each | self assert: ( Smalltalk includesKey: each ) ].
	aPackage sourceGlobalNames do: 
			[ :each |
			| value |
			value := Smalltalk at: each.
			self assert: value owningPackage identicalTo: aPackage ].
	aPackage untracedGlobals do: [ :each | self assert: ( Smalltalk includesKey: each ) ]!

verifyTestPackageResources: scribbleTestPackage
	| resourceIds scribbleTestDefaultViewId scribbleTestViewId |
	resourceIds := scribbleTestPackage allResourceIdentifiers.
	self assert: resourceIds size equals: 2.
	scribbleTestDefaultViewId := ResourceIdentifier class: ( Smalltalk at: #ScribbleTest )
				name: 'Default scribble test view'.
	self assert: ( resourceIds includes: scribbleTestDefaultViewId ).
	self assert: scribbleTestDefaultViewId owningPackage equals: scribbleTestPackage.
	self assertNotNil: scribbleTestDefaultViewId resource.
	scribbleTestViewId := ResourceIdentifier class: ( Smalltalk at: #Scribble ) name: 'Scribble test'.
	self assert: ( resourceIds includes: scribbleTestViewId ).
	self assert: scribbleTestViewId owningPackage equals: scribbleTestPackage.
	self assertNotNil: scribbleTestViewId resource! !

!PackageTest categoriesForMethods!
behaviorFromName:!helpers!private! !
assertPreDolphin7PackageRefused:!helpers!private! !
checkNoTestPackageContents!helpers!private! !
checkTestPackageContents!helpers!private! !
fileNamesIn:!helpers!private! !
loadAndTestPackage:!helpers!private! !
loadTestAndUninstallPackage:!helpers!private! !
loadTestPackage:!helpers!private! !
paxHeaderOf:!helpers!private! !
setUp!private!running! !
tearDown!private!running! !
testBehaviorFromName!public!unit tests! !
testBootClass!public!unit tests! !
testLoad60Pax!public!unit tests! !
testLoad70Pax!public!unit tests! !
testLoadPacRefused!public!unit tests! !
testLoadPreDolphin7Pax!public!unit tests! !
testLoadedPackagesAreWellFormed!public!unit tests! !
testLooseResourceIdentifiers!public!unit tests! !
testPackageFileNamesArePax!public!unit tests! !
testPropertyManager!public!unit tests! !
testSaveAndReload!public!unit tests! !
testTimestampInitialized!public!unit tests! !
uninstallTestPackages!private!running! !
verifyAbsoluteExistingClass:!helpers!private! !
verifyAbsoluteExistingName:!helpers!private! !
verifyAbsoluteSmalltalkBindingReference:!helpers!private! !
verifyPackageElementNamesAreAbsolute:!helpers!private! !
verifyPackageElementsExist:!helpers!private! !
verifyTestPackageResources:!helpers!private! !
!

