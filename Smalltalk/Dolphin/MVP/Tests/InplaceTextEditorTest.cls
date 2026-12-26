"Filed out from Dolphin Smalltalk"!

PresenterTest subclass: #InplaceTextEditorTest
	instanceVariableNames: 'clipboard savedText host'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

InplaceTextEditorTest guid: ( GUID fromString: '{f5c0a24d-9521-4497-9801-efc620bbaf9a}' )!

InplaceTextEditorTest comment: ''!

!InplaceTextEditorTest categoriesForClass!Unclassified! !

!InplaceTextEditorTest methodsFor!

classToTest
	^InplaceTextEditor!

initializePresenter
	"The editor opens over the view that has the focus, so give it one"

	host := Shell show.
	host setFocus.
	presenter := self classToTest createOn: 'a 🐬' asValue!

setUp
	clipboard := Clipboard current.
	savedText := clipboard getTextOrEmpty.
	super setUp!

tearDown
	super tearDown.
	host ifNotNil: [ host isOpen ifTrue: [ host destroy ] ].
	"savedText is nil if setUp couldn't read the clipboard; don't hide that error behind another one"
	savedText ifNotNil: [ :text | clipboard setText: text ]!

testPaste
	| result expected toPaste |
	toPaste := 'Pasted 🍺 should not be truncated'.
	clipboard setText: toPaste.
	self assert: clipboard getText equals: toPaste.
	presenter show.
	presenter view selectionRange: ( 3 to: presenter view textLength ).
	presenter pasteClipboard.
	result := presenter view plainText.
	expected := 'a ' , toPaste.
	self assert: result equals: expected.
	presenter ok.
	self assert: presenter value equals: expected! !

!InplaceTextEditorTest categoriesForMethods!
classToTest!helpers!private! !
initializePresenter!private!Running! !
setUp!private!Running! !
tearDown!public!Running! !
testPaste!public!unit tests! !
!

