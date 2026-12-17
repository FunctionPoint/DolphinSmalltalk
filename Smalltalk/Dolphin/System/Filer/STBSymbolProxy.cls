"Filed out from Dolphin Smalltalk"!

STBProxy subclass: #STBSymbolProxy
	instanceVariableNames: 'string'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

STBSymbolProxy guid: ( GUID fromString: '{87b4c6f3-026e-11d3-9fd7-00a0cc3e4a32}' )!

STBSymbolProxy comment: 'STBSymbolProxy represents a Symbol in binary (STB) and literal (STL) data saved by Dolphin 4.x and earlier, and is needed only to read that data. Later versions save a <Symbol> directly.'!

!STBSymbolProxy categoriesForClass!System-Binary storage! !

!STBSymbolProxy methodsFor!

stbFixup: inFiler at: anInteger 
	| anObject |
	anObject := self value.
	inFiler fixup: anInteger to: anObject.
	^anObject!

value
	^string asSymbol! !

!STBSymbolProxy categoriesForMethods!
stbFixup:at:!converting!public! !
value!converting!public! !
!

