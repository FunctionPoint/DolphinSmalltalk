"Filed out from Dolphin Smalltalk"!

DesktopDoubleBufferedView subclass: #DesktopAnimation
	instanceVariableNames: 'animationView desktopBitmap stepProcess stepStartTime animations'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

DesktopAnimation guid: ( GUID fromString: '{bd9e41ef-0b73-476b-895f-a018d06e0fb0}' )!

DesktopAnimation comment: ''!

!DesktopAnimation categoriesForClass!MVP-Views! !

!DesktopAnimation methodsFor!

addAnimation: aSymbol duringMs: anIntervalOfInteger 
	animations add: anIntervalOfInteger -> aSymbol!

animationView
	^animationView!

endAnimations
	!

frameRate
	^30!

initialize	
	super initialize.
	animations := OrderedCollection new.!

isRunning
	^stepProcess notNil!

onDestroyed
	self stopStepProcess.
	^super onDestroyed!

onViewCreated
	super onViewCreated.
	animationView := self.
	[ self onViewStarted ] postToInputQueue!

onViewStarted
	self saveDesktopBackground.
	self startStepProcess!

processAnimations
	| ms performedAnimation |
	ms := self stepTimeMs.
	performedAnimation := false.
	animations do: 
			[ :each | 
			( ms >= each key start and: [ ms <= each key stop ] ) 
				ifTrue: 
					[ self perform: each value with: ( ms - each key start ) / each key size * 100.0.
					performedAnimation := true ] ].
	performedAnimation ifFalse: [ self endAnimations ]!

render
	self graphics drawImage: desktopBitmap.
	self processAnimations!

saveDesktopBackground
	desktopBitmap := GdiplusBitmap extent: self extent.
	desktopBitmap graphics doWithCanvas: 
			[ :canvas | 
			canvas 
				bitBlt: View desktop canvas
				rectangle: ( ( self mapPoint: 0 @ 0 to: View desktop ) extent: self extent )
				to: 0 @ 0
				rop: SRCCOPY ]!

startStepProcess
	self stopStepProcess.
	stepStartTime := Time millisecondClockValue.
	stepProcess := [
			[ Processor sleep: 1000 // self frameRate.
			self step ] repeat ] fork!

step
	self render.
	animationView repaint!

stepTimeMs
	^Time millisecondClockValue-stepStartTime!

stopStepProcess
	self isRunning ifTrue: [
		stepProcess terminate.
		stepProcess := nil ]! !

!DesktopAnimation categoriesForMethods!
addAnimation:duringMs:!public! !
animationView!private! !
endAnimations!public! !
frameRate!constants!public! !
initialize!private! !
isRunning!private!testing! !
onDestroyed!event handling!private! !
onViewCreated!private! !
onViewStarted!initializing!private! !
processAnimations!private! !
render!public! !
saveDesktopBackground!private! !
startStepProcess!initializing!private! !
step!operations!private! !
stepTimeMs!public! !
stopStepProcess!initializing!private! !
!

!DesktopAnimation class methodsFor!

forRectangle: aRectangle 
	^( self new create )
		rectangle: aRectangle;
		yourself! !

!DesktopAnimation class categoriesForMethods!
forRectangle:!instance creation!public! !
!

