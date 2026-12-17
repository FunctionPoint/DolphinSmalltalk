"Filed out from Dolphin Smalltalk"!

Win32Structure subclass: #TVINSERTSTRUCTW
	instanceVariableNames: ''
	classVariableNames: '_OffsetOf_hInsertAfter _OffsetOf_hParent _OffsetOf_item'
	poolDictionaries: ''
	classInstanceVariableNames: ''!

TVINSERTSTRUCTW guid: ( GUID fromString: '{87b4c618-026e-11d3-9fd7-00a0cc3e4a32}' )!

TVINSERTSTRUCTW addClassConstant: '_OffsetOf_hInsertAfter' value: 16r8!
TVINSERTSTRUCTW addClassConstant: '_OffsetOf_hParent' value: 16r0!
TVINSERTSTRUCTW addClassConstant: '_OffsetOf_item' value: 16r10!

TVINSERTSTRUCTW comment: ''!

!TVINSERTSTRUCTW categoriesForClass!External-Data-Structured-Win32! !

!TVINSERTSTRUCTW methodsFor!

hInsertAfter: anInteger
	"Set the receiver's 'hInsertAfter' field to the value of the argument, anInteger"

	bytes uintPtrAtOffset: _OffsetOf_hInsertAfter put: anInteger!

hParent: anInteger
	"Set the receiver's 'hParent' field to the value of the argument, anInteger"

	bytes uintPtrAtOffset: _OffsetOf_hParent put: anInteger!

item
	"Answer the <TVITEMEXW> value of the receiver's 'item' field."

	^TVITEMEXW fromAddress: bytes yourAddress + _OffsetOf_item!

item: aTVITEMEXW
	"Set the receiver's 'item' field to the value of the argument, aTVITEMEXW"

	aTVITEMEXW
		replaceBytesOf: bytes
		from: ##( _OffsetOf_item + 1 )
		to: ##( _OffsetOf_item + TVITEMEXW basicByteSize )
		startingAt: 1! !

!TVINSERTSTRUCTW categoriesForMethods!
hInsertAfter:!**compiled accessors**!public! !
hParent:!**compiled accessors**!public! !
item!**compiled accessors**!public! !
item:!**compiled accessors**!public! !
!

!TVINSERTSTRUCTW class methodsFor!

defineFields
	"Define the layout of the Win32 TVINSERTSTRUCT structure.
		self compileDefinition
	"

	self
		defineField: #hParent type: UINT_PTRField writeOnly offset: 0;
		defineField: #hInsertAfter type: UINT_PTRField writeOnly offset: 8;
		defineField: #item type: ( StructureField type: TVITEMEXW ) offset: 16 "read/write so can get pointer to embedded TVITEM"!

getFieldNames
	^#( #hParent #hInsertAfter #item )! !

!TVINSERTSTRUCTW class categoriesForMethods!
defineFields!public!template definition! !
getFieldNames!**compiled accessors**!constants!private! !
!

