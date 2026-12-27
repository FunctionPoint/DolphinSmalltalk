"Filed out from Dolphin Smalltalk"!

DolphinTest subclass: #LagoonTests
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

LagoonTests guid: ( GUID fromString: '{1d062465-a28b-438e-882d-da296eb78bfa}' )!

LagoonTests comment: ''!

!LagoonTests categoriesForClass!Unclassified! !

!LagoonTests methodsFor!

nopMethod!

testConvertFromExecutable
	"A stripper saved when applications were deployed as executables must come back with the name of an image file.
	This one was saved by version 6 with the executable name 'Apps\My.App.exe', the stub file 'Custom.exe', and unattended."

	| stripper |
	stripper := Object fromBinaryStoreBytes: #[ 33 83 84 66 32 52 32 70 22 13 0 6 0 0 0 73 109 97 103 101 83 116 114 105 112 112 101 114 0 0 0 0 0 0 0 0 18 1 0 0 15 0 0 0 65 112 112 115 92 77 121 46 65 112 112 46 101 120 101 154 0 0 0 18 1 0 0 16 0 0 0 68 111 108 112 104 105 110 32 77 86 80 32 66 97 115 101 18 1 0 0 21 0 0 0 82 117 110 116 105 109 101 83 101 115 115 105 111 110 77 97 110 97 103 101 114 239 191 37 2 0 0 0 0 0 0 0 0 0 0 0 0 18 1 0 0 10 0 0 0 67 117 115 116 111 109 46 101 120 101 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 249 255 255 255 0 0 0 0 0 0 0 0 ].
	self assert: stripper imageFileName equals: 'Apps\My.App.img'.
	self assert: stripper isUnattended.
	self assert: ( stripper instVarAt: ( ImageStripper indexOfInstVar: 'flags' ) )
		equals: ( ImageStripper defaultOptions bitOr: 16r1000000 ).
	self assertIsNil: ( stripper instVarAt: ( ImageStripper indexOfInstVar: '_unused9' ) )!

testExternalStructureAfterTemplateRemoval

	"Test the behavior of ExternalStructure after the removal of the ability to instantiate templates during image stripping (specifically its ability to handle canUnderstand:)
	Regression test for #1095"

	| externalStructureMethodDict externalStructureClassMethodDict basicImageStripperMethodDict  |

	"Cache current and instantiate copy methodDictionaries to enable partial run of image stripper without destroying the system"
	externalStructureMethodDict := ExternalStructure methodDictionary copy.
	externalStructureClassMethodDict := ExternalStructure class methodDictionary copy.
	basicImageStripperMethodDict := BasicImageStripper methodDictionary copy.

	[ ExternalStructure
		methodDictionary: externalStructureMethodDict copy;
		flushMethodCache.
	ExternalStructure class 
		methodDictionary: externalStructureClassMethodDict copy;
		flushMethodCache.
	BasicImageStripper 
		methodDictionary: 
			( basicImageStripperMethodDict copy
				at: #uncheckedRemoveClass: put: ( ##( self )>>#nopMethod ); "We don't actually want to remove classes"
				yourself );
		flushMethodCache.

	ImageStripper newForTests compileExternalStructuresNow: {ExternalStructure}.

	self assert: ExternalStructure template isNil.
	self shouldnt: [ ExternalStructure canUnderstand: #anything ] raise: MessageNotUnderstood.
	self assert: ( ExternalStructure canUnderstand: #value ).
	self deny: ( ExternalStructure canUnderstand: #vAlUe ) ] ensure: 
		[ ExternalStructure methodDictionary: externalStructureMethodDict; flushMethodCache.
		ExternalStructure class methodDictionary: externalStructureClassMethodDict; flushMethodCache.
		BasicImageStripper methodDictionary: basicImageStripperMethodDict; flushMethodCache ].

	"Ensure things are back to normal"
	self assert: ExternalStructure template notNil!

testImageFileName
	| stripper |
	stripper := ImageStripper new.
	self deny: stripper canDeploy.
	stripper imageFileName: 'My App'.
	self assert: stripper canDeploy.
	self assert: stripper imageFileName equals: 'My App.img'.
	self assert: stripper imageFilePath equals: ( FileLocator imageRelative localFileSpecFor: 'My App.img' ).
	self assert: stripper logFileName equals: ( FileLocator imageRelative localFileSpecFor: 'My App.xml' )!

testRunningImageNotReplaced
	| stripper |
	stripper := ImageStripper new.
	stripper imageFileName: SessionManager current imageFileName asUppercase.
	self should: [ stripper checkImageFilePath ] raise: Error.
	stripper imageFileName: 'Other.img'.
	self shouldnt: [ stripper checkImageFilePath ] raise: Error!

testWizardLabelsNotCutOff
	"Every label and checkbox on the pages of the deployment wizard must have room for its text."

	| stripper wizard steps |
	stripper := ImageStripper new.
	stripper rootPackage: self class owningPackage.
	wizard := ApplicationDeploymentWizard createOn: stripper asValue.
	[ wizard view show.
	steps := wizard view viewNamed: 'Steps'.
	steps subViews size timesRepeat: 
			[ "The layout of a card is brought up to date when its messages are processed"
			SessionManager inputState pumpMessages.
			steps currentCard allSubViews do: 
					[ :each |
					| size |
					size := self textSizeOf: each.
					self
						assert: size x <= each clientExtent x & ( size y <= each clientExtent y )
						description: [ 'Text cut off: ' , each text printString ] ].
			steps nextCard ] ]
			ensure: [ wizard view destroy ]!

textSizeOf: aView
	"Private - Answer the size that aView needs to show all its text, 0@0 if it is neither a label nor a checkbox."

	| size rect |
	( aView isKindOf: CheckBox )
		ifTrue: 
			[ size := SIZE new.
			"BCM_GETIDEALSIZE"
			aView
				sendMessage: 16r1601
				wParam: 0
				lpParam: size.
			^size asPoint ].
	( aView isKindOf: StaticText ) ifFalse: [ ^0 @ 0 ].
	"A line break at the end needs no room"
	rect := RECT origin: 0 @ 0 extent: aView clientExtent x @ 0.
	UserLibrary default
		drawTextEx: ( aView canvas
				font: aView actualFont;
				yourself ) asParameter
		lpchText: aView text trimBlanks
		cchText: -1
		lprc: rect
		dwDTFormat: ##( Win32Constants.DT_CALCRECT | Win32Constants.DT_WORDBREAK )
		lpDTParams: nil.
	^0 @ rect height! !

!LagoonTests categoriesForMethods!
nopMethod!helpers!private! !
testConvertFromExecutable!public!unit tests! !
testExternalStructureAfterTemplateRemoval!public!unit tests! !
testImageFileName!public!unit tests! !
testRunningImageNotReplaced!public!unit tests! !
testWizardLabelsNotCutOff!public!unit tests! !
textSizeOf:!helpers!private! !
!

