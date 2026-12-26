"Filed out from Dolphin Smalltalk"!

HttpServerObject subclass: #HttpServerSession
	instanceVariableNames: 'id'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

HttpServerSession guid: ( GUID fromString: '{77c3d5a1-f791-4f39-9cce-04d18e62994d}' )!

HttpServerSession comment: ''!

!HttpServerSession categoriesForClass!Unclassified! !

!HttpServerSession methodsFor!

close
	self lib httpCloseServerSession: self id!

id
	^id!

initialize
	id := self lib createServerSession! !

!HttpServerSession categoriesForMethods!
close!public! !
id!public! !
initialize!private! !
!

