"Filed out from Dolphin Smalltalk"!

Object subclass: #BootTestClass
	instanceVariableNames: ''
	classVariableNames: 'Log'
	poolDictionaries: ''
	classInstanceVariableNames: ''!

BootTestClass guid: ( GUID fromString: '{5b0d8a3e-7c1f-4e57-9a2d-3f6b1c9e8d41}' )!

BootTestClass comment: 'BootTestClass is the boot class of the package BootTest, which PackageTest loads. Its class-side #initialize and #boot record the order in which they run.'!

!BootTestClass categoriesForClass!Kernel-Tests! !

!BootTestClass class methodsFor!

boot
	Log add: #boot!

initialize
	Log := OrderedCollection with: #initialize!

log
	^Log! !

!BootTestClass class categoriesForMethods!
boot!initializing!public! !
initialize!initializing!private! !
log!accessing!public! !
!

