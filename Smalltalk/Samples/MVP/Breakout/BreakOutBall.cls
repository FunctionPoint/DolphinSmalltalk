"Filed out from Dolphin Smalltalk"!

BreakOutObject subclass: #BreakOutBall
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

BreakOutBall guid: ( GUID fromString: '{cac62f19-769e-410f-8754-630535c5b564}' )!

BreakOutBall comment: ''!

!BreakOutBall categoriesForClass!Unclassified! !

!BreakOutBall methodsFor!

defaultExtent
	"Private - Answer the default size of the receiver. "

	^10@10!

drawOn: aCanvas
	"Draws the receiver on aCanvas"

	aCanvas 
		pen: ( Pen color: self color );
		brush: ( Brush color: self color );
		ellipse: self rectangle! !

!BreakOutBall categoriesForMethods!
defaultExtent!constants!private! !
drawOn:!drawing!operations!public! !
!

