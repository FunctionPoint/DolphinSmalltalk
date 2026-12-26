"Filed out from Dolphin Smalltalk"!

ExternalStructure subclass: #DEVNAMES
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

DEVNAMES guid: ( GUID fromString: '{776a9e91-190a-4ea6-969c-92bc7b280ad9}' )!

DEVNAMES comment: 'See [DolphinImageFolder]/Idb/Documentation for details

(C) 2006 Ian Bartholomew
ian@idb.me.uk
Public Domain Freeware'!

!DEVNAMES categoriesForClass!IDB Goodies! !

!DEVNAMES methodsFor!

deviceName
	#JamesFoster.
	^self stringAtOffset: self wDeviceOffset!

driverName
	#JamesFoster.
	^self stringAtOffset: self wDriverOffset!

outputName
	#JamesFoster.
	^self stringAtOffset: self wOutputOffset!

stringAtOffset: anInteger
	"Private - Answer the string that starts anInteger characters (not bytes) from the start of the structure."

	^Utf16String fromAddress: bytes yourAddress + ( anInteger * Utf16String elementSize )! !

!DEVNAMES categoriesForMethods!
deviceName!accessing!public! !
driverName!accessing!public! !
outputName!accessing!public! !
stringAtOffset:!helpers!private! !
!

!DEVNAMES class methodsFor!

defineFields
	"Define the fields of the Win32 DEVNAMES structure.
	DEVNAMES compileDefinition
	DEVNAMES decompileDefinition
		
	typedef struct _deviNAMES
		WORD wDriverOffset;
		WORD wDeviceOffset;
		WORD wOutputOffset;
		WORD wDefault;
		// strings follow here
		} DEVNAMES"

	self
		defineField: #wDriverOffset type: WORDField new;
		defineField: #wDeviceOffset type: WORDField new;
		defineField: #wOutputOffset type: WORDField new;
		defineField: #wDefault type: WORDField new! !

!DEVNAMES class categoriesForMethods!
defineFields!initializing!public! !
!

