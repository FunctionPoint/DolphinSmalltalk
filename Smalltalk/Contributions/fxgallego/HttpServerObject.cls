"Filed out from Dolphin Smalltalk"!

Object subclass: #HttpServerObject
	instanceVariableNames: 'lib'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

HttpServerObject guid: ( GUID fromString: '{7b0e8449-2c26-4746-8033-5372855f37ec}' )!

HttpServerObject comment: ''!

!HttpServerObject categoriesForClass!Unclassified! !

!HttpServerObject methodsFor!

lib
	lib ifNil: [ lib := self class library ].
	^lib! !

!HttpServerObject categoriesForMethods!
lib!public! !
!

!HttpServerObject class methodsFor!

library
	^HttpApiLibrary default!

new
	^super new initialize! !

!HttpServerObject class categoriesForMethods!
library!public! !
new!public! !
!

