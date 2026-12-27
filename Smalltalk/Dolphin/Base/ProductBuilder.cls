"Filed out from Dolphin Smalltalk"!

Object subclass: #ProductBuilder
	instanceVariableNames: 'descriptions packages deferredMethods'
	classVariableNames: 'Folders SkipsTests'
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ProductBuilder guid: ( GUID fromString: '{4dc72d2f-4399-460f-8220-20128515a832}' )!

ProductBuilder comment: 'ProductBuilder builds the packages of the product that aren''t installed yet, in one pass, from the description of them that the VM reads from the sources (VMLibrary>>readProduct:, which ProductObjects.cpp describes).

It first defines everything that the sources define, for all packages: it registers the packages, declares their globals, defines their pools, then their classes in hierarchy order, then the attributes of the classes, such as their GUIDs and class constants, then their global aliases, and compiles their methods. Only then does Smalltalk code of the packages run: package by package, in the order in which they load, the methods with compile-time expressions (##( ... )) or external calls are compiled, the protocols of the classes are declared, the binary globals are loaded, and the package is initialized (Package>>initializeAndBoot).

It sends the messages that the chunks of the package files and class files send when a package is loaded, but in that order. A product package may have no install script.

When the VM has built the image from the sources, #completeBase gives the classes and methods of the base package their categories, and the classes their protocols.'!

!ProductBuilder categoriesForClass!Development! !

!ProductBuilder methodsFor!

build
	"Build the packages of the product that aren't installed yet."

	| manager |
	self read.
	manager := Package manager.
	manager beNotProcessingEvents.
	[ self
		definePackages;
		declareGlobals;
		definePools;
		defineClasses;
		defineAliases;
		compileMethods;
		initializePackages ]
			ensure: 
				[ manager
					beProcessingEvents;
					loadedChanged ]!

categorize: aCompiledMethod as: anArray
	"Private - Give aCompiledMethod the categories of the method that anArray
	describes. They aren't logged (#storeCategories), as the boot has no change
	log."

	aCompiledMethod categories: ( ( anArray at: 4 ) collect: [ :each | each asMethodCategory ] ) asOrderedCollection!

classOf: anArray
	"Private - Answer the class or metaclass of the method that anArray
	describes."

	| class |
	class := Smalltalk at: ( anArray at: 1 ) asSymbol.
	^( anArray at: 2 ) ifTrue: [ class class ] ifFalse: [ class ]!

compile: anArray
	"Private - Compile the method that anArray describes, and give it its
	categories."

	| method |
	method := [ ( self classOf: anArray ) compile: ( anArray at: 3 ) ]
				on: CompilerWarningNotification
				do: 
					[ :warning |
					( self isCompilerTestData: ( anArray at: 1 ) )
						ifTrue: [ warning resume ]
						ifFalse: [ warning pass ] ].
	method isNil ifTrue: [ ^self ].
	self categorize: method as: anArray!

compileMethods
	"Private - Compile the methods of all packages, package by package, with the
	loose methods first, then the methods of the classes in hierarchy order. A
	method with a compile-time expression or an external call waits for the
	turn of its package in the initialization (#compile:deferring:)."

	deferredMethods := IdentityDictionary new.
	[ descriptions with: packages
		do: 
			[ :each :package |
			| deferred byClass |
			deferred := OrderedCollection new.
			( each at: 19 ) do: [ :method | self compile: method deferring: deferred ].
			byClass := Dictionary new.
			( each at: 18 ) do: [ :method | ( byClass at: ( method at: 1 ) ifAbsentPut: [ OrderedCollection new ] ) add: method ].
			( self hierarchyOrderOf: ( each at: 17 ) ) do: 
					[ :class |
					( byClass at: ( class at: 1 ) ifAbsent: [ #() ] )
						do: [ :method | self compile: method deferring: deferred ] ].
			deferredMethods at: package put: deferred ] ]
			on: MethodCompileFailed
			do: 
				[ :ex |
				ex
					beep;
					resumeWithStubMethod ]!

compile: anArray deferring: anOrderedCollection
	"Private - Compile the method that anArray describes, unless it has to wait
	for the initialization of the packages before its own: then add it to
	anOrderedCollection. Those are the methods with a compile-time expression,
	and those with an external call, whose argument types the compiler looks up
	in the VM's registry, which the initialization of packages fills (IUnknown,
	VARIANT, ...)."

	| source |
	source := anArray at: 3.
	( #( '##(' 'stdcall:' 'cdecl:' ) anySatisfy: [ :each | ( source indexOfSubCollection: each ) > 0 ] )
		ifTrue: [ anOrderedCollection add: anArray ]
		ifFalse: [ self compile: anArray ]!

completeBase
	"Give the classes and methods of the base package what the VM leaves to
	Smalltalk when it builds the image from the sources
	(BootSessionManager class>>bootstrap:folders:skipTests:): their categories, and the protocols
	of the classes."

	| base |
	base := self readProduct first.
	( base at: 19 ) , ( base at: 18 )
		do: [ :each | self categorize: ( self classOf: each ) >> ( each at: 5 ) asSymbol as: each ].
	( base at: 17 ) do: 
			[ :each |
			self
				defineCategories: each;
				defineProtocols: each ]!

declareGlobals
	"Private - Declare the globals of all packages, with the value nil."

	packages do: [ :each | each declareGlobals ]!

defineAliases
	"Private - Define the global aliases of all packages."

	descriptions do: 
			[ :each |
			( each at: 16 )
				do: [ :alias | Smalltalk at: ( alias at: 1 ) asSymbol put: ( Smalltalk at: ( alias at: 2 ) asSymbol ) ] ]!

defineAttributes: anArray
	"Private - Give the class that anArray describes its attributes: its GUID,
	class constants, flags, comment and categories."

	| class |
	class := Smalltalk at: ( anArray at: 1 ) asSymbol.
	( anArray at: 8 ) ifNotNil: [ :guid | class guid: ( ( Smalltalk at: ( anArray at: 9 ) asSymbol ) fromString: guid ) ].
	( anArray at: 12 )
		do: [ :each | class addClassConstant: ( self literal: ( each at: 1 ) ) value: ( Compiler evaluate: ( each at: 2 ) ) ].
	( anArray at: 14 ) ifTrue: [ class isAbstract: true ].
	( anArray at: 15 ) ifTrue: [ class isIndirection: true ].
	( anArray at: 16 ) ifTrue: [ class isNullTerminated: true ].
	( anArray at: 10 ) ifNotNil: [ :comment | class comment: ( self literal: comment ) ].
	self defineCategories: anArray!

defineCategories: anArray
	"Private - Give the class that anArray describes its categories, if it has
	any."

	| class |
	( anArray at: 11 ) isEmpty ifTrue: [ ^self ].
	class := Smalltalk at: ( anArray at: 1 ) asSymbol.
	class categories: ( ( anArray at: 11 ) collect: [ :each | class classCategoryClass name: each ] ) asOrderedCollection!

defineClass: anArray
	"Private - Define the class that anArray describes, without its
	attributes."

	| superclass |
	superclass := ( anArray at: 2 ) ifNotNil: [ :name | Smalltalk at: name asSymbol ].
	superclass
		perform: ( #( #subclass:instanceVariableNames:classVariableNames:poolDictionaries:classInstanceVariableNames: #variableSubclass:instanceVariableNames:classVariableNames:poolDictionaries:classInstanceVariableNames: #variableByteSubclass:instanceVariableNames:classVariableNames:poolDictionaries:classInstanceVariableNames: )
				at: ( anArray at: 3 ) + 1 )
		withArguments: { ( anArray at: 1 ) asSymbol. self literal: ( anArray at: 4 ). self literal: ( anArray at: 5 ). self literal: ( anArray at: 6 ). self literal: ( anArray at: 7 ) }!

defineClasses
	"Private - Define the classes of all packages, in hierarchy order, then
	give them their attributes, which can name classes of later packages."

	| all |
	all := OrderedCollection new.
	descriptions do: [ :each | all addAll: ( each at: 17 ) ].
	all := self hierarchyOrderOf: all.
	all do: [ :each | self defineClass: each ].
	all do: [ :each | self defineAttributes: each ]!

definePackages
	"Private - Make the packages and add them to the package manager."

	packages := descriptions collect: [ :each | self newPackage: each ].
	packages do: [ :each | Package manager addPackage: each ]!

definePool: anArray
	"Private - Define the pool that anArray describes, with its constants."

	| name pool |
	name := ( anArray at: 1 ) asSymbol.
	pool := ( Smalltalk at: ( anArray at: 2 ) asSymbol ) named: name.
	Smalltalk at: name put: pool.
	( anArray at: 3 ) do: [ :each | pool at: ( self literal: ( each at: 1 ) ) put: ( self poolValue: each ) ].
	pool shrink!

definePools
	"Private - Define the pools of all packages."

	descriptions do: [ :each | ( each at: 20 ) do: [ :pool | self definePool: pool ] ]!

defineProtocols: anArray
	"Private - Declare the protocols of the class that anArray describes."

	| class |
	class := Smalltalk at: ( anArray at: 1 ) asSymbol.
	( anArray at: 13 ) do: 
			[ :each |
			( ( each at: 2 ) ifTrue: [ class class ] ifFalse: [ class ] )
				methodProtocol: ( each at: 1 ) asSymbol
				attributes: ( ( each at: 3 ) collect: [ :attribute | attribute asSymbol ] )
				selectors: ( ( each at: 4 ) collect: [ :selector | selector asSymbol ] ) ]!

hierarchyOrderOf: aCollection
	"Private - Answer the class descriptions in aCollection in an order in which
	each comes after that of its superclass, if that is in the collection too."

	| byName ordered visit |
	byName := Dictionary new.
	aCollection do: [ :each | byName at: ( each at: 1 ) put: each ].
	ordered := OrderedCollection new: aCollection size.
	visit := nil.
	visit := 
			[ :each |
			( byName removeKey: ( each at: 1 ) ifAbsent: [] )
				ifNotNil: 
					[ ( each at: 2 ) ifNotNil: [ :superName | ( byName lookup: superName ) ifNotNil: [ :superclass | visit value: superclass ] ].
					ordered addLast: each ] ].
	aCollection do: [ :each | visit value: each ].
	^ordered!

initializePackages
	"Private - Initialize each package in the order in which they load: compile
	the methods that waited for it (#compile:deferring:), declare the protocols of its
	classes, which need all their methods, load its binary globals and run its
	initialization. Then finish its loading as Package>>load does."

	| manager |
	manager := Package manager.
	packages with: descriptions
		do: 
			[ :each :description |
			[ ( deferredMethods at: each ) do: [ :method | self compile: method ] ] on: MethodCompileFailed
				do: 
					[ :ex |
					ex
						beep;
						resumeWithStubMethod ].
			( description at: 17 ) do: [ :class | self defineProtocols: class ].
			each
				loadBinaryGlobals;
				initializeAndBoot;
				removePAXProperties;
				synchronizeNames;
				setPrerequisites: nil.
			manager
				trigger: #packageInstalled: with: each;
				observePackage: each ]!

isCompilerTestData: aString
	"Private - Answer whether the class named aString holds data for tests,
	whose methods compile with warnings on purpose: its class side defines
	#isCompilerTestData. Look in the sources, as that method may not be
	compiled yet."

	^descriptions anySatisfy: 
			[ :each |
			( each at: 18 ) anySatisfy: 
					[ :method |
					( method at: 2 ) and: [ ( method at: 1 ) = aString and: [ ( method at: 5 ) = 'isCompilerTestData' ] ] ] ]!

literal: aString
	"Private - Answer aString as the compiler would make it a literal: it can't
	be changed."

	^aString
		isImmutable: true;
		yourself!

newPackage: anArray
	"Private - Answer a new <Package> as anArray describes it, as the header of
	its package file makes it."

	| package path stream |
	( ( anArray at: 15 ) anySatisfy: [ :each | #( 'preinstall' 'postinstall' ) includes: ( each at: 1 ) ] )
		ifTrue: [ ^self error: 'The package ' , ( anArray at: 1 ) , ' has an install script' ].
	package := Package name: ( self literal: ( anArray at: 1 ) ).
	package paxVersion: ( anArray at: 3 ).
	( anArray at: 7 ) ifNotNil: [ :preDeclare | package preDeclareClassesOnLoad: preDeclare ].
	( anArray at: 6 ) ifNotNil: [ :name | package bootClassName: name asSymbol ].
	package basicComment: ( self literal: ( anArray at: 4 ) ).
	( anArray at: 5 ) ifNotNil: [ :version | package basicPackageVersion: ( self literal: version ) ].
	( anArray at: 15 )
		do: [ :each | package basicScriptAt: ( each at: 1 ) asSymbol put: ( self literal: ( each at: 2 ) ) ].
	( anArray at: 8 ) do: [ :each | package classNames add: each asSymbol ].
	( anArray at: 9 ) do: 
			[ :each |
			package methodNames
				add: ( ( each at: 2 )
						ifTrue: [ self literal: ( each at: 1 ) , ' class' ]
						ifFalse: [ ( each at: 1 ) asSymbol ] ) -> ( each at: 3 ) asSymbol ].
	( anArray at: 10 ) do: [ :each | package globalNames add: each asSymbol ].
	package binaryGlobalNames: ( ( anArray at: 11 ) collect: [ :each | each asSymbol ] ) asSet.
	package globalAliases: ( ( anArray at: 12 ) collect: [ :each | each asSymbol ] ) asSet.
	package setPrerequisites: ( ( anArray at: 13 ) collect: [ :each | self literal: each ] ).
	( anArray at: 14 )
		ifNotNil: [ :names | package setManualPrerequisites: ( names collect: [ :each | self literal: each ] ) ].
	path := FileLocator installRelative localFileSpecFor: ( anArray at: 2 ).
	package setPackageFileName: path.
	stream := FileStream read: path.
	[ package timestamp: stream file lastWriteTime asInteger ] ensure: [ stream close ].
	^package!

packagePaths
	"Answer an <OrderedCollection> of the paths of all packages of the product,
	relative to the installation folder, in the order in which they load. The
	VM reads them from the sources."

	^( self readProduct collect: [ :each | each at: 2 ] ) asOrderedCollection!

poolValue: anArray
	"Private - Answer the value of the pool constant that anArray describes: a
	number, String, Boolean or object in binary form."

	| value kind |
	value := anArray at: 2.
	kind := anArray at: 3.
	kind == 1 ifTrue: [ ^self literal: value ].
	"The VM decodes the bytes of an object in binary form"
	kind == 3 ifTrue: [ ^Object fromBinaryStoreBytes: value ].
	^Compiler evaluate: value!

read
	"Private - Read the description of the product from the sources, and keep
	that of the packages that aren't installed yet."

	descriptions := self readProduct reject: [ :each | Package manager includesPackageNamed: ( each at: 1 ) ]!

readProduct
	"Private - Answer the descriptions of all packages of the product, which the
	VM reads from the sources, in the order in which they load."

	| answer errors |
	answer := VMLibrary default
				readProduct: FileLocator installRelative basePath asUtf16String
				folders: ( $| join: self class folders ) asUtf16String
				skipTests: self class skipsTests.
	errors := answer at: 1.
	errors isEmpty
		ifFalse: 
			[ | stream |
			stream := String writeStream.
			errors do: [ :each | stream nextPutAll: each ] separatedBy: [ stream cr ].
			^self error: stream contents ].
	^answer at: 2! !

!ProductBuilder categoriesForMethods!
build!operations!public! !
categorize:as:!helpers!private! !
classOf:!helpers!private! !
compile:!helpers!private! !
compile:deferring:!helpers!private! !
compileMethods!operations!private! !
completeBase!operations!public! !
declareGlobals!operations!private! !
defineAliases!operations!private! !
defineAttributes:!helpers!private! !
defineCategories:!helpers!private! !
defineClass:!helpers!private! !
defineClasses!operations!private! !
definePackages!operations!private! !
definePool:!helpers!private! !
definePools!operations!private! !
defineProtocols:!helpers!private! !
hierarchyOrderOf:!helpers!private! !
initializePackages!operations!private! !
isCompilerTestData:!helpers!private! !
literal:!helpers!private! !
newPackage:!helpers!private! !
packagePaths!accessing!public! !
poolValue:!helpers!private! !
read!operations!private! !
readProduct!helpers!private! !
!

!ProductBuilder class methodsFor!

build
	"Build the packages of the product that aren't installed yet, from the
	sources."

	self new build!

folders
	"Answer an <Array> of the paths of the folders whose packages make up the
	product, each relative to the installation folder or absolute, as the VM
	booted the image from them (Dolphin.exe -bootstrap)."

	^Folders ifNil: [ #( 'Smalltalk' ) ]!

folders: anArray skipTests: aBoolean
	"Set the paths of the folders whose packages make up the product, and
	whether it leaves out the folders called Tests. The boot sets them from its
	command line, and the image reads the product from them again later."

	Folders := anArray.
	SkipsTests := aBoolean!

fullFolderPath: aString
	"Private - Answer the full path of the folder aString, which is relative to the
	installation folder or absolute, in lower case and ending in a path delimiter."

	^( File appendPathDelimiter: ( File fullPathOf: aString relativeTo: FileLocator installRelative basePath ) )
		asLowercase!

isUserPackage: aPackage
	"Answer whether aPackage is in one of the user's folders of the product
	(#userFolders)."

	| path |
	path := ( File fullPathOf: aPackage packageFileName ) asLowercase.
	^self userFolders anySatisfy: [ :each | path beginsWith: each ]!

skipsTests
	"Answer whether the product leaves out the packages in folders called Tests."

	^SkipsTests == true!

userFolders
	"Answer the full paths, in lower case and ending in a path delimiter, of the
	user's folders of the product: those that neither hold nor lie in the
	runtime (Smalltalk\Dolphin) or the IDE (Smalltalk\IDE)."

	| system |
	system := #( 'Smalltalk\Dolphin' 'Smalltalk\IDE' ) collect: [ :each | self fullFolderPath: each ].
	^( self folders collect: [ :each | self fullFolderPath: each ] ) reject: 
			[ :folder | system anySatisfy: [ :each | ( folder beginsWith: each ) or: [ each beginsWith: folder ] ] ]! !

!ProductBuilder class categoriesForMethods!
build!operations!public! !
folders!accessing!public! !
folders:skipTests:!accessing!public! !
fullFolderPath:!helpers!private! !
isUserPackage:!public!testing! !
skipsTests!accessing!public! !
userFolders!accessing!public! !
!

