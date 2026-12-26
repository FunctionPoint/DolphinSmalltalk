"Filed out from Dolphin Smalltalk"!

ExternalStructure subclass: #DEVMODEW
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

DEVMODEW guid: ( GUID fromString: '{526194aa-5060-4688-a4f4-d2d25aafd0b4}' )!

DEVMODEW comment: 'DEVMODEW is an <ExternalStructure> class to represent the Win32 structure of the same name, a printer''s settings as the Unicode print and page setup dialogs answer them. <DEVMODE> is the ANSI form.'!

!DEVMODEW categoriesForClass!IDB Goodies! !

!DEVMODEW methodsFor!

deviceName
	"Answer the name of the printer, which Windows cuts off at 31 characters."

	^self dmDeviceName! !

!DEVMODEW categoriesForMethods!
deviceName!accessing!public! !
!

!DEVMODEW class methodsFor!

defineFields
	"Define the fields of the Win32 DEVMODEW structure (wingdi.h), in its form for printers."

	self
		beUncompiled;
		defineField: #dmDeviceName type: ( StringField type: Utf16String length: 32 ) beReadOnly;
		defineField: #dmSpecVersion type: WORDField new;
		defineField: #dmDriverVersion type: WORDField new;
		defineField: #dmSize type: WORDField new;
		defineField: #dmDriverExtra type: WORDField new;
		defineField: #dmFields type: DWORDField new;
		defineField: #dmOrientation type: SWORDField new;
		defineField: #dmPaperSize type: SWORDField new;
		defineField: #dmPaperLength type: SWORDField new;
		defineField: #dmPaperWidth type: SWORDField new;
		defineField: #dmScale type: SWORDField new;
		defineField: #dmCopies type: SWORDField new;
		defineField: #dmDefaultSource type: SWORDField new;
		defineField: #dmPrintQuality type: SWORDField new;
		defineField: #dmColor type: SWORDField new;
		defineField: #dmDuplex type: SWORDField new;
		defineField: #dmYResolution type: SWORDField new;
		defineField: #dmTTOption type: SWORDField new;
		defineField: #dmCollate type: SWORDField new;
		defineField: #dmFormName type: ( StringField type: Utf16String length: 32 ) beReadOnly;
		defineField: #dmLogPixels type: WORDField new;
		defineField: #dmBitsPerPel type: DWORDField new;
		defineField: #dmPelsWidth type: DWORDField new;
		defineField: #dmPelsHeight type: DWORDField new;
		defineField: #dmDisplayFlags type: DWORDField new;
		defineField: #dmDisplayFrequency type: DWORDField new;
		defineField: #dmICMMethod type: DWORDField new;
		defineField: #dmICMIntent type: DWORDField new;
		defineField: #dmMediaType type: DWORDField new;
		defineField: #dmDitherType type: DWORDField new;
		defineField: #dmReserved1 type: DWORDField filler;
		defineField: #dmReserved2 type: DWORDField filler;
		defineField: #dmPanningWidth type: DWORDField filler;
		defineField: #dmPanningHeight type: DWORDField filler! !

!DEVMODEW class categoriesForMethods!
defineFields!public!template definition! !
!

