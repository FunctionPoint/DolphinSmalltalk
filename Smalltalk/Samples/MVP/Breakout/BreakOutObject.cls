"Filed out from Dolphin Smalltalk"!

AnimationObject subclass: #BreakOutObject
	instanceVariableNames: 'extent color'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

BreakOutObject guid: ( GUID fromString: '{81bedc98-cedf-45d0-8c53-c2ac6970ed55}' )!

BreakOutObject comment: ''!

!BreakOutObject categoriesForClass!Unclassified! !

!BreakOutObject methodsFor!

color
	"Answer the value of the receiver's ''color'' instance variable."

	^color!

color: anObject
	"Set the value of the receiver's ''color'' instance variable to the argument, anObject."

	color := anObject!

defaultColor
	"Private - Answer the default colour of the receiver. "

	^Color white!

defaultExtent
	"Private - Answer the default size of the receiver. "

	^30@30!

drawOn: aCanvas
	"Draws the receiver on aCanvas"

	aCanvas fillRectangle: self rectangle brush: ( Brush color: self color )!

extent
	"Answer the value of the receiver's ''extent'' instance variable."

	^extent!

extent: anObject
	"Set the value of the receiver's ''extent'' instance variable to the argument, anObject."

	extent := anObject!

initialize
	"Private - Initialize the receiver"

	super initialize.
	self extent: self defaultExtent; color: self defaultColor!

rectangle
	"Answer the bounding rectangle of the receiver"

	^Rectangle center: self position truncated extent: self extent
! !

!BreakOutObject categoriesForMethods!
color!accessing!public! !
color:!accessing!public! !
defaultColor!constants!private! !
defaultExtent!constants!private! !
drawOn:!drawing!operations!public! !
extent!accessing!public! !
extent:!accessing!public! !
initialize!initializing!private! !
rectangle!accessing!public! !
!

