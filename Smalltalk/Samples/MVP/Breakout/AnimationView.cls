"Filed out from Dolphin Smalltalk"!

View subclass: #AnimationView
	instanceVariableNames: 'frontSurface backSurface'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

AnimationView guid: ( GUID fromString: '{ec44cb00-a8fd-11d3-b206-00900002b6ed}' )!

AnimationView comment: 'An AnimationView is suitable for double-buffered animation. A drawing can be composed on the back surface and then rapidly flipped to be the visible front surface.

'!

!AnimationView categoriesForClass!Unclassified! !

!AnimationView methodsFor!

backCanvas
	"Answer a <Canvas> onto the back surface"

	^backSurface canvas
		backcolor: self backcolor;
		yourself
		!

flip
	"Flip the current back surface to the front and paint it. The new backsurface is cleared."

	| tempSurface |
	tempSurface := frontSurface.
	frontSurface := backSurface.
	frontSurface drawOn: self canvas at: 0@0 extent: frontSurface extent.
	backSurface := tempSurface.
	self backCanvas erase.

	!

initialize
	"Private - Initialize the receiver"

	super initialize.
	self setModel: ( ListModel with: OrderedCollection new ).
	!

initializeSurfacesFor: aPointExtent
	"Private - Initialize the front and back surfaces for a view size of aPointExtent"

	| canvas |

	frontSurface notNil ifTrue: [ frontSurface free ].
	backSurface notNil ifTrue: [ backSurface free ].

	canvas := self canvas.
	frontSurface := Bitmap compatible: canvas extent: aPointExtent.
	backSurface := Bitmap compatible: canvas extent: aPointExtent.
	self backCanvas erase.
	self flip.

!

onCreated: anEvent
	"Handler for view created "

	super onCreated: anEvent.
	self initializeSurfacesFor: self extent.
!

onPaintRequired: aPaintEvent
	"Handler for aPaintEvent. Draws the current front surface to the screen"

	| canvas |
	frontSurface notNil ifTrue: [
		canvas := aPaintEvent canvas.
		frontSurface drawOn: canvas at: 0@0 extent: frontSurface extent ]!

onPositionChanged: aPositionEvent
	"Handle a window position change event (move or resize). In the case of a resize
	we allocate correct size bitmaps for the front and back surfaces"

	aPositionEvent isResize ifTrue: [
		self initializeSurfacesFor: aPositionEvent extent ].
	^super onPositionChanged: aPositionEvent!

render
	"Render the background image"

	| canvas |
	canvas := self backCanvas.
	self model do: [ :each | each drawOn: canvas ].
	canvas free.
	! !

!AnimationView categoriesForMethods!
backCanvas!accessing!public! !
flip!operations!public! !
initialize!initializing!private! !
initializeSurfacesFor:!initializing!private! !
onCreated:!event handling!public! !
onPaintRequired:!event handling!public! !
onPositionChanged:!event handling!public! !
render!operations!public! !
!

