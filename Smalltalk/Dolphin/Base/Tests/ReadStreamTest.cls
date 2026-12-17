"Filed out from Dolphin Smalltalk"!

PositionableStreamTest subclass: #ReadStreamTest
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ReadStreamTest guid: ( GUID fromString: '{29dd0ab5-9ebf-496f-aef0-ffc5ba1c2017}' )!

ReadStreamTest comment: ''!

!ReadStreamTest categoriesForClass!Unclassified! !

!ReadStreamTest methodsFor!

streamClass
	^ReadStream!

streamWith: aString 
	"Private - Answer a <gettableStream> of the type the receiver is testing, on the <String> argument."

	^( self streamOn: aString )
		setToEnd;
		yourself!

testNextOfUnreferencedStream
	"The primitive replaces a stream that only the stack refers to with its result, which can free the stream.
	Writing to it after that corrupts the VM's free lists, and the VM crashes."

	| string character |
	character := Character value: 16r6587.
	string := String with: character.
	200000 timesRepeat: [ self assert: string readStream next equals: character ]!

testPositionBoundsError
	| stream pos |
	pos := 5.
	stream := self streamOn: String new.
	self 
		should: [ stream position: pos ]
		raise: BoundsError
		matching: [ :e | e receiver == stream and: [ e tag == 5 ] ]! !

!ReadStreamTest categoriesForMethods!
streamClass!helpers!private! !
streamWith:!helpers!private! !
testNextOfUnreferencedStream!public!unit tests! !
testPositionBoundsError!public!unit tests! !
!

