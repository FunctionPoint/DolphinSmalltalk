"Filed out from Dolphin Smalltalk"!

Object subclass: #FinalizationRecorder
	instanceVariableNames: 'name log referent'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

FinalizationRecorder guid: ( GUID fromString: '{5ff87f85-60ef-4d92-91c0-4d7e6eca1e3e}' )!

FinalizationRecorder comment: 'FinalizationRecorder is a test class whose instances add their name to a log when they are finalized.

Instance Variables:
	name		<Object>. Added to the log.
	log			<OrderedCollection>.
	referent	<Object>. Any object, to keep it alive.
'!

!FinalizationRecorder categoriesForClass!Unclassified! !

!FinalizationRecorder methodsFor!

finalize
	log addLast: name!

name: anObject log: anOrderedCollection
	name := anObject.
	log := anOrderedCollection.
	self beFinalizable!

referent: anObject
	referent := anObject! !

!FinalizationRecorder categoriesForMethods!
finalize!finalizing!public! !
name:log:!initializing!public! !
referent:!accessing!public! !
!

