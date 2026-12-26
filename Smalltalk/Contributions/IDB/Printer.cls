"Filed out from Dolphin Smalltalk"!

Object subclass: #Printer
	instanceVariableNames: 'hDevNames hDevMode rtMargin margins selectionRange pageRange pageRangeLimits titleBlock printerCanvas'
	classVariableNames: ''
	poolDictionaries: 'PrintingConstants Win32Constants'
	classInstanceVariableNames: ''!

Printer guid: ( GUID fromString: '{38d2291d-3137-45ff-9573-b92ae401f1a8}' )!

Printer comment: 'See [DolphinImageFolder]/Idb/Documentation for details

(C) 2006 Ian Bartholomew
ian@idb.me.uk
Public Domain Freeware'!

!Printer categoriesForClass!IDB Goodies! !

!Printer methodsFor!

defaultTitleBlock
	^nil!

initialize
	super initialize.
	hDevMode := hDevNames := printerCanvas := 0.
	titleBlock := self defaultTitleBlock.
	self showPageSetupDialog: false.
	self showPrintDialog: false selectionRange: ( 1 to: 0 )!

margins
	^margins!

pageRange
	^pageRange!

pageRangeLimits: anObject
	pageRangeLimits := anObject!

pageSize
	^( printerCanvas getDeviceCaps: PHYSICALWIDTH ) @ ( printerCanvas getDeviceCaps: PHYSICALHEIGHT )!

print: aView
	self print: aView selectionRange: aView selectionRange!

print: aView selectionRange: anInterval
	( self showPrintDialog: true selectionRange: anInterval )
		ifNotNil:
			[ self setPrinterCanvas.
			aView printDocumentTo: self ]!

printerCanvas
	^printerCanvas!

printPreview: aView
	| printPreviewShell |
	printPreviewShell := PrintPreviewShell show.
	printPreviewShell printer: self documentView: aView!

printPreview: aView for: aPrintPreviewShell
	self setPrinterCanvas.
	aView printPreviewDocumentTo: self for: aPrintPreviewShell!

selectionRange
	^selectionRange!

setPrinterCanvas
	| kernel devMode devNames hDC |
	kernel := KernelLibrary default.
	devMode := kernel globalLock: hDevMode.
	devNames := DEVNAMES fromAddress: ( kernel globalLock: hDevNames ).
	hDC := GDILibrary default
		createDC: devNames driverName
		lpszDevice: devNames deviceName
		lpszOutput: devNames outputName
		lpInitData: devMode.
	kernel
		globalUnlock: hDevNames;
		globalUnlock: hDevMode.
	self assert: [ hDC notNil ].
	printerCanvas := PrinterCanvas withOwnedDC: hDC!

showPageSetupDialog: aBoolean
	"aBoolean is false if we don't want the dialog to be displayed, just set the defaults"

	| pageSetupDlg active apiResult |
	active := View active.
	pageSetupDlg := PAGESETUPDLG new.
	pageSetupDlg
		ownerView: active;
		hDevMode: hDevMode;
		hDevNames: hDevNames.
	rtMargin
		ifNotNil:
			[ pageSetupDlg
				rtMargin: rtMargin;
				flags: pageSetupDlg flags | PSD_MARGINS ].
	aBoolean
		ifFalse:
			[ pageSetupDlg
				flags: pageSetupDlg flags | PSD_RETURNDEFAULT;
				hDevMode: 0;
				hDevNames: 0 ].
	apiResult := [ SessionManager inputState startIdleTimer: active.
	ComDlgLibrary default pageSetupDlg: pageSetupDlg asParameter ]
		ensure: [ SessionManager inputState stopIdleTimer: active ].
	apiResult
		ifTrue:
			[ rtMargin := RECT fromRectangle: pageSetupDlg rtMargin asRectangle.
			margins := ( pageSetupDlg flags anyMask: PSD_INHUNDREDTHSOFMILLIMETERS )
				ifTrue:
					[ "convert mm margin to inches"
					( rtMargin topLeft / 2.54 corner: rtMargin bottomRight / 2.54 ) truncated ]
				ifFalse: [ rtMargin asRectangle ].
			hDevMode := pageSetupDlg hDevMode copy.
			hDevNames := pageSetupDlg hDevNames copy ]
		ifFalse:
			[ | error |
			( error := ComDlgLibrary default commDlgExtendedError ) = 0
				ifFalse: [ self error: 'PageSetupDialog error: ' , error printString ].
			^nil ]!

showPrintDialog: showBoolean selectionRange: anInterval
	"aBoolean is false if we don't want the dialog to be displayed, just set the defaults"

	| printDlg active apiResult |
	printDlg := PRINTDLGW new.
	active := View active.
	printDlg
		ownerView: active;
		flags: ##( PD_USEDEVMODECOPIES | PD_ALLPAGES );
		nFromPage: 1;
		nToPage: 1;
		nMinPage: 1;
		nMaxPage: ( pageRangeLimits ifNil: [ 16rFFFF ] ifNotNil: [ pageRangeLimits stop ] );
		nCopies: 1;
		hDC: 0;
		hDevMode: hDevMode;
		hDevNames: hDevNames.
	anInterval isEmpty ifTrue: [ printDlg flags: printDlg flags | PD_NOSELECTION ].
	showBoolean
		ifFalse:
			[ printDlg
				flags: printDlg flags | PD_RETURNDEFAULT;
				hDevMode: 0;
				hDevNames: 0 ].
	apiResult := [ SessionManager inputState startIdleTimer: active.
	ComDlgLibrary default printDlg: printDlg asParameter ]
		ensure: [ SessionManager inputState stopIdleTimer: active ].
	apiResult
		ifTrue:
			[ selectionRange := ( printDlg flags anyMask: PD_SELECTION ) ifTrue: [ anInterval ].
			pageRange := ( printDlg flags anyMask: PD_PAGENUMS )
				ifTrue: [ printDlg nFromPage to: printDlg nToPage ].
			hDevMode := printDlg hDevMode copy.
			hDevNames := printDlg hDevNames copy ]
		ifFalse:
			[ | error |
			( error := ComDlgLibrary default commDlgExtendedError ) = 0
				ifFalse:
					[ printerCanvas := nil.
					self error: 'PrintSetupDialog error: ' , error printString ].
			^nil ]!

titleBlock
	^titleBlock!

titleBlock: anObject
	"
	[:printerCanvas :pageNumber :leftMargin :rightMargin | 
		]"

	titleBlock := anObject! !

!Printer categoriesForMethods!
defaultTitleBlock!accessing!defaults!public! !
initialize!initializing!public! !
margins!accessing!public! !
pageRange!accessing!public! !
pageRangeLimits:!accessing!public! !
pageSize!accessing!public! !
print:!operations!printing!public! !
print:selectionRange:!operations!printing!public! !
printerCanvas!accessing!public! !
printPreview:!operations!public! !
printPreview:for:!operations!public! !
selectionRange!accessing!public! !
setPrinterCanvas!operations!printing!public! !
showPageSetupDialog:!operations!public! !
showPrintDialog:selectionRange:!operations!public! !
titleBlock!accessing!public! !
titleBlock:!accessing!public! !
!

!Printer class methodsFor!

new
	^super new initialize!

printerNames
	| size printerInfo count |
	#JamesFoster.
	"The names come back separated by nulls. If the buffer is too small, they are cut off two characters
	before its end."
	size := 1024.
	
	[ printerInfo := Utf16String new: size.
	count := KernelLibrary default
		getProfileString: 'devices'
		keyName: nil
		default: ''
		returnedString: printerInfo
		size: size.
	count >= ( size - 2 ) ]
		whileTrue: [ size := size * 2 ].
	^( ( printerInfo copyFrom: 1 to: count ) subStrings: Character null ) select: [ :each | each notEmpty ]!

selectPrinterNameWithPrompt: promptString default: defaultString
	| list |
	#JamesFoster.
	list := self printerNames asOrderedCollection.
	( list includes: defaultString )
		ifTrue:
			[ list
				remove: defaultString;
				addFirst: defaultString ].
	^ChoicePrompter choices: list caption: promptString! !

!Printer class categoriesForMethods!
new!object creation!public! !
printerNames!accessing!public! !
selectPrinterNameWithPrompt:default:!helpers!public! !
!

