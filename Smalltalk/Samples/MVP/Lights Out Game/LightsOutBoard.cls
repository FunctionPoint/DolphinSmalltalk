"Filed out from Dolphin Smalltalk"!

Model subclass: #LightsOutBoard
	instanceVariableNames: 'cells'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

LightsOutBoard guid: ( GUID fromString: '{c0d9d90b-0267-4c2f-8ab8-4d1d2ef59d56}' )!

LightsOutBoard comment: ''!

!LightsOutBoard categoriesForClass!Unclassified! !

!LightsOutBoard methodsFor!

cells
	^cells!

setSize: anInteger 
	cells := ( 1 to: anInteger squared ) collect: [ :each | true asValue ]!

size
	^cells size sqrt truncated! !

!LightsOutBoard categoriesForMethods!
cells!public! !
setSize:!private! !
size!public! !
!

!LightsOutBoard class methodsFor!

defaultSize
	^10!

new
	^self withSize: self defaultSize!

withSize: anInteger
	^super new setSize: anInteger! !

!LightsOutBoard class categoriesForMethods!
defaultSize!private! !
new!public! !
withSize:!public! !
!

