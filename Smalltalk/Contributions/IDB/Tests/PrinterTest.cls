"Filed out from Dolphin Smalltalk"!

TestCase subclass: #PrinterTest
	instanceVariableNames: 'printer shell'
	classVariableNames: ''
	poolDictionaries: 'PrintDialogConstants PrintingConstants'
	classInstanceVariableNames: ''!

PrinterTest guid: ( GUID fromString: '{ff878568-23a0-43d5-939b-d82226446b3e}' )!

PrinterTest comment: 'PrinterTest tests <Printer> and the structures behind the print and page setup dialogs, with the default settings of the default printer. It shows no dialogs and prints nothing. The tests are skipped if there is no printer.'!

!PrinterTest categoriesForClass!IDB Goodies! !

!PrinterTest methodsFor!

setUp
	super setUp.
	self skipUnless: [ Printer printerNames notEmpty ].
	printer := Printer new!

tearDown
	shell ifNotNil: [ shell destroy ].
	printer ifNotNil: [ printer printerCanvas free ].
	super tearDown!

testMargins
	| margins |
	margins := printer margins.
	self assert: margins class identicalTo: Rectangle.
	self assert: ( margins left between: 0 and: 10000 ).
	self assert: ( margins top between: 0 and: 10000 )!

testPageSetupDefaults
	| dialog |
	dialog := PAGESETUPDLG new.
	dialog flags: PSD_RETURNDEFAULT.
	self assert: ( ComDlgLibrary default pageSetupDlg: dialog ).
	self verifyNames: dialog.
	self assert: ( dialog orientation between: 1 and: 2 ).
	self assert: dialog paperSize > 0!

testPreviewMultilineTextEdit
	self verifyPreview: MultilineTextEdit!

testPreviewRichTextEdit
	self verifyPreview: RichTextEdit!

testPreviewScintillaView
	self verifyPreview: ScintillaView!

testPrintDialogDefaults
	| dialog |
	dialog := PRINTDLGW new.
	dialog flags: PD_RETURNDEFAULT.
	self assert: ( ComDlgLibrary default printDlg: dialog ).
	self verifyNames: dialog!

testStructureSizes
	"The sizes of the Unicode structures on x64"

	self assert: DEVMODEW byteSize equals: 220.
	self assert: DEVNAMES byteSize equals: 8.
	self assert: PAGESETUPDLG byteSize equals: 128!

verifyNames: dialog
	"The name in the DEVMODEW is cut off at 31 characters"

	| name |
	name := dialog deviceNameFromDevNames.
	self assert: ( Printer printerNames anySatisfy: [ :each | each = name ] ).
	self assert: dialog deviceNameFromDevMode notEmpty.
	self assert: ( name beginsWith: dialog deviceNameFromDevMode ).
	self assert: dialog driverName notEmpty.
	self assert: dialog outputName notEmpty!

verifyPreview: viewClass
	"Every page must be formatted, and formatting must come to an end"

	| view text preview pages titles |
	shell := ShellView new create.
	view := viewClass new.
	view
		parentView: shell;
		create.
	text := String writeStream.
	1 to: 300
		do: 
			[ :i |
			text
				nextPutAll: 'Line ';
				print: i;
				cr ].
	view text: text contents.
	titles := OrderedCollection new.
	printer titleBlock: [ :canvas :page :left :right | titles addLast: page ].
	preview := PrintPreviewShell new.
	preview instVarAt: ( preview class allInstVarNames indexOf: 'currentPage' ) put: 2.
	printer printPreview: view for: preview.
	pages := preview instVarNamed: 'lastPage'.
	self assert: ( pages between: 2 and: 30 ).
	self assert: titles asArray equals: #( 2 ).
	self assert: ( preview instVarNamed: 'bitmap' ) extent equals: printer pageSize.
	( preview instVarNamed: 'bitmap' ) free! !

!PrinterTest categoriesForMethods!
setUp!public!running! !
tearDown!public!running! !
testMargins!public!unit tests! !
testPageSetupDefaults!public!unit tests! !
testPreviewMultilineTextEdit!public!unit tests! !
testPreviewRichTextEdit!public!unit tests! !
testPreviewScintillaView!public!unit tests! !
testPrintDialogDefaults!public!unit tests! !
testStructureSizes!public!unit tests! !
verifyNames:!helpers!private! !
verifyPreview:!helpers!private! !
!
