"Filed out from Dolphin Smalltalk"!

PresenterTest subclass: #SmalltalkWorkspaceTest
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

SmalltalkWorkspaceTest guid: ( GUID fromString: '{6bb24dc3-1c9a-49ac-a5e2-143892b9350c}' )!

SmalltalkWorkspaceTest comment: ''!

!SmalltalkWorkspaceTest categoriesForClass!Unclassified! !

!SmalltalkWorkspaceTest methodsFor!

classToTest
	^SmalltalkWorkspace!

doReformatSource
	| query |
	query := presenter commandPolicy query: ( CommandDescription command: #reformatSource ).
	self assert: query isEnabled.
	presenter reformatSource!

testDrawingTechnology
	"With DirectWrite on, workspaces use Scintilla's DirectWrite mode that retains each frame (#directWriteRetain), not plain
	#directWrite, which shows the text area black while the caret blinks on some systems. See SmalltalkWorkspace class>>drawingTechnology."

	| useDirectWrite |
	useDirectWrite := SmalltalkWorkspace useDirectWrite.

	[ SmalltalkWorkspace useDirectWrite: true.
	"A workspace opened with DirectWrite on"
	self destroyPresenter.
	self initializePresenter.
	self assert: self view drawingTechnology identicalTo: #directWriteRetain.
	self deny: self view isDrawingBuffered.
	"Switching the option off and on again changes the open workspaces"
	SmalltalkWorkspace useDirectWrite: false.
	self assert: self view drawingTechnology identicalTo: #default.
	self assert: self view isDrawingBuffered.
	SmalltalkWorkspace useDirectWrite: true.
	self assert: self view drawingTechnology identicalTo: #directWriteRetain.
	self deny: self view isDrawingBuffered ]
			ensure: [ SmalltalkWorkspace useDirectWrite: useDirectWrite ]!

testReformatSource
	"The IDE's Reformat command, with the formatter's default setting of a space inside brackets"

	| spaceInsideBrackets |
	spaceInsideBrackets := RBSourceFormatter spaceInsideBrackets.
	RBSourceFormatter spaceInsideBrackets: true.

	[ presenter text: '[:foo :bar | foo foo. bar bar] value: #foo value: #bar'.
	self doReformatSource.
	self assert: presenter text equals: '
[ :foo :bar |
foo foo.
bar bar ] value: #foo value: #bar'.
	"No selection, cursor positioned at end"
	self assert: presenter selectionRange equals: ( 61 to: 60 ) ]
			ensure: [ RBSourceFormatter spaceInsideBrackets: spaceInsideBrackets ]!

testReformatSourcePartial
	presenter text: '[:foo :bar | foo foo. bar bar] value: #foo value: #bar'.
	"Just the body of the block"
	presenter selectionRange: ( 14 to: 29 ).
	self doReformatSource.
	self assert: presenter text equals: '[:foo :bar | foo foo.
bar bar] value: #foo value: #bar'.
	"No selection, cursor positioned after reformatted text"
	self assert: presenter selectionRange equals: ( 31 to: 30 )!

verifyUpgradedView: anInteger identifier: aResourceIdentifier
	| view expectedViewClass |
	view := self view.
	expectedViewClass := ##( IdentityDictionary withAll: {
						#resource_Multiline_text -> MultilineTextEdit.
						#resource_Rich_text -> RichTextEdit.
						#resource_Default_view -> RichTextEdit.
						#resource_Method_source -> RichTextEdit.
					} )
				at: aResourceIdentifier selector.
	self assert: view isKindOf: expectedViewClass.
	self assert: view isOpen! !

!SmalltalkWorkspaceTest categoriesForMethods!
classToTest!helpers!private! !
doReformatSource!helpers!private! !
testDrawingTechnology!public!unit tests! !
testReformatSource!public!unit tests! !
testReformatSourcePartial!public!unit tests! !
verifyUpgradedView:identifier:!helpers!private! !
!

