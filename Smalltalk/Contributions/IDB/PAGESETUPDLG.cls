"Filed out from Dolphin Smalltalk"!

Win32Structure subclass: #PAGESETUPDLG
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

PAGESETUPDLG guid: ( GUID fromString: '{c96162d4-5dd4-43d1-a305-e90d67357d91}' )!

PAGESETUPDLG comment: 'See [DolphinImageFolder]/Idb/Documentation for details

(C) 2006 Ian Bartholomew
ian@idb.me.uk
Public Domain Freeware'!

!PAGESETUPDLG categoriesForClass!IDB Goodies! !

!PAGESETUPDLG methodsFor!

defaultFlag
	#JamesFoster.
	^self devNamesDo: [ :devNames | devNames wDefault ]!

deviceNameFromDevMode
	#JamesFoster.
	^self devModeDo: [ :devMode | devMode deviceName ]!

deviceNameFromDevNames
	#JamesFoster.
	^self devNamesDo: [ :devMode | devMode deviceName ]!

devModeDo: aBlock
	| hDevMode pDevMode |
	#JamesFoster.
	hDevMode := self hDevMode.
	( pDevMode := KernelLibrary default globalLock: hDevMode ) ifNil: [ ^nil ].
	^[ aBlock value: ( DEVMODEW fromAddress: pDevMode ) ]
		ensure: [ KernelLibrary default globalUnlock: hDevMode ]!

devNamesDo: aBlock
	| hDevNames pDevNames |
	#JamesFoster.
	hDevNames := self hDevNames.
	( pDevNames := KernelLibrary default globalLock: hDevNames ) ifNil: [ ^self ].
	^[ aBlock value: ( DEVNAMES fromAddress: pDevNames ) ]
		ensure: [ KernelLibrary default globalUnlock: hDevNames ]!

driverName
	#JamesFoster.
	^self devNamesDo: [ :devMode | devMode driverName ]!

dwSize: anObject
	"Set the receiver's dwSize field to the value of anObject."

	bytes dwordAtOffset: 0 put: anObject!

orientation
	#JamesFoster.
	^self devModeDo: [ :devMode | devMode dmOrientation ]!

outputName
	#JamesFoster.
	^self devNamesDo: [ :devNames | devNames outputName ]!

ownerView: aView
	"Set the parent window for the dialog to aView."

	| hWnd |
	hWnd := aView asParameter.
	hWnd isNull ifFalse: [ self hwndOwner: hWnd ]!

paperSize
	#JamesFoster.
	^self devModeDo: [ :devMode | devMode dmPaperSize ]! !

!PAGESETUPDLG categoriesForMethods!
defaultFlag!accessing!public! !
deviceNameFromDevMode!accessing!public! !
deviceNameFromDevNames!accessing!public! !
devModeDo:!helpers!public! !
devNamesDo:!helpers!public! !
driverName!accessing!public! !
dwSize:!**compiled accessors**!public! !
orientation!accessing!public! !
outputName!accessing!public! !
ownerView:!accessing!public! !
paperSize!accessing!public! !
!

!PAGESETUPDLG class methodsFor!

defineFields
	"Define the fields of the Win32 PAGESETUPDLGW structure.

		PAGESETUPDLG compileDefinition
		PAGESETUPDLG decompileDefinition

	typedef struct tagPSD { 
		DWORD lStructSize; 
		HWND hwndOwner; 
		HGLOBAL hDevMode; 
		HGLOBAL hDevNames; 
		DWORD Flags; 
		POINT ptPaperSize; 
		RECT rtMinMargin; 
		RECT rtMargin; 
		HINSTANCE hInstance; 
		LPARAM lCustData; 
		LPPAGESETUPHOOK lpfnPageSetupHook; 
		LPPAGEPAINTHOOK lpfnPagePaintHook; 
		LPCWSTR lpPageSetupTemplateName; 
		HGLOBAL hPageSetupTemplate; } PAGESETUPDLGW, *LPPAGESETUPDLGW; "

	self
		defineField: #dwSize type: DWORDField writeOnly beOverride;
		defineField: #hwndOwner type: UINT_PTRField writeOnly;
		defineField: #hDevMode type: HANDLEField new;
		defineField: #hDevNames type: HANDLEField new;
		defineField: #flags type: DWORDField new;
		defineField: #ptPaperSize type: ( StructureField type: POINTL );
		defineField: #rtMinMargin type: ( StructureField type: RECT );
		defineField: #rtMargin type: ( StructureField type: RECT );
		defineField: #hInstance type: UINT_PTRField filler;
		defineField: #lCustData type: UINT_PTRField filler;
		defineField: #lpfnPageSetupHook type: ( PointerField type: ExternalAddress ) beFiller;
		defineField: #lpfnPagePaintHook type: ( PointerField type: ExternalAddress ) beFiller;
		defineField: #lpPageSetupTemplateName type: ( PointerField type: Utf16String ) beFiller;
		defineField: #hPageSetupTemplate type: HANDLEField filler! !

!PAGESETUPDLG class categoriesForMethods!
defineFields!initializing!public! !
!

