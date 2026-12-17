"Filed out from Dolphin Smalltalk"!

ExternalLibrary subclass: #LexillaLibrary
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

LexillaLibrary guid: ( GUID fromString: '{99735e6a-a0c7-46b9-b726-76918cf8872f}' )!

LexillaLibrary comment: 'ExternalLibrary class to wrap Lexilla.dll, the library of Scintilla''s lexers. Since Scintilla 5 the lexers are no longer part of the Scintilla DLL: a ScintillaView that is to use one of them (rather than lexing in the image with a <ScintillaStyler>, the #container lexer) gets an instance from #createLexer: and passes it to the control with SCI_SETILEXER. Lexers are known by name only.'!

!LexillaLibrary categoriesForClass!External-Libraries! !

!LexillaLibrary methodsFor!

createLexer: aString
	"Answer a new instance (an ILexer5*) of the lexer named aString, or a null pointer if there is no lexer with that name."

	<stdcall: void* CreateLexer lpstr>
	^self invalidCall: _failureCode!

getLexerCount
	"Private - Answer the number of lexers in the library."

	<stdcall: sdword GetLexerCount>
	^self invalidCall: _failureCode!

getLexerName: indexInteger name: aString buflength: lengthInteger
	"Private - Copy the name of the lexer with the zero-based index, indexInteger, into the buffer aString."

	<stdcall: void GetLexerName dword lpstr sdword>
	^self invalidCall: _failureCode!

lexerNames
	"Answer an <Array> of the names (<Symbol>s) of all the lexers in the library, in the library's order."

	| buf |
	buf := String newFixed: 256.
	^( 0 to: self getLexerCount - 1 ) collect: 
			[ :index |
			self
				getLexerName: index
				name: buf
				buflength: buf size.
			buf trimNulls asSymbol ]! !

!LexillaLibrary categoriesForMethods!
createLexer:!operations!public! !
getLexerCount!enquiries!private! !
getLexerName:name:buflength:!enquiries!private! !
lexerNames!enquiries!public! !
!

!LexillaLibrary class methodsFor!

fileName
	"Answer the host system file name of the external library which the receiver represents"

	^'Lexilla'! !

!LexillaLibrary class categoriesForMethods!
fileName!constants!public! !
!

