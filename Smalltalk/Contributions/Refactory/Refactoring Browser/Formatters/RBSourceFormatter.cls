"Filed out from Dolphin Smalltalk"!

StParseNodeVisitor subclass: #RBSourceFormatter
	instanceVariableNames: 'codeStream lineStart indent'
	classVariableNames: 'MaxLineLength PeriodsAtEndOfMethod SpaceAfterReturn SpaceInsideBrackets'
	poolDictionaries: ''
	classInstanceVariableNames: ''!

RBSourceFormatter guid: ( GUID fromString: '{9fd4de67-3c87-4496-87b9-7c3cf9655f65}' )!

RBSourceFormatter isAbstract: true!

RBSourceFormatter comment: 'RBSourceFormatter is the abstract class of <StParseNodeVisitor>s that pretty print Smalltalk source code.

Instance Variables:
	codeStream	<PositionableStream>	the stream we are writing our output to
	lineStart		<Integer>	the position of the character that started the current line. This is used for calculating the line length.
	indent		<Integer>	how many times are we indenting a new line -- indents are normally tabs but could be any whitespace string
'!

!RBSourceFormatter categoriesForClass!Refactory-ParseTree Matching! !

!RBSourceFormatter methodsFor!

bracketWith: bracketString around: aBlock 
	bracketString isEmpty ifTrue: [ ^ aBlock value ].
	codeStream nextPut: bracketString first.
	^ aBlock ensure: [ codeStream nextPut: bracketString last ]!

currentLineLength
	^ codeStream position - lineStart!

format: aNode
	| source |
	self visitNode: aNode.
	source := codeStream contents.
	self class spaceInsideBrackets ifTrue: [ source := self class addSpaceInsideBrackets: source ].
	self class spaceAfterReturn ifTrue: [ source := self class addSpaceAfterReturn: source ].
	^ source!

formatArray: anArrayNode 
	^ self subclassResponsibility!

formatExternalCallName: aStExternalCallNode 
	| name |
	name := aStExternalCallNode nameOrOrdinal.
	( name isInteger or: [ Symbol isLiteralSymbol: name ] ) 
		ifTrue: [ codeStream display: name ]
		ifFalse: [ codeStream print: name ]!

formatMethodBodyFor: aMethodNode 
	^ self subclassResponsibility!

formatMethodPatternFor: aMethodNode 
	^ self subclassResponsibility!

formatStatementCommentsFor: aStatementNode
	^ self subclassResponsibility!

formatTagFor: aMethodNode 
	#rbFix.	"The Dolphin parser is enhanced to actually parse primitives into nodes, so we must visit those nodes"
	"aMethodNode primitiveSources do:
			[:each | 
			codeStream nextPutAll: each.
			self newLine]"
	aMethodNode tag ifNotNil: [ :tag | self visitNode: tag ]!

indent: anInteger
	indent := anInteger!

indent: anInteger around: aBlock 
	indent := indent + anInteger.
	^ aBlock ensure: [ indent := indent - anInteger ]!

initialize
	super initialize.
	indent := lineStart := 0.
	codeStream := WriteStream on: ( Utf8String new: 256 )!

isLineTooLong: aString
	^ self currentLineLength + aString size >= self maxLineLength!

maxLineLength
	^ self class maxLineLength!

newLine
	^ self subclassResponsibility!

space
	codeStream space!

visitAnnotationNode: anStPrimitiveNode
	codeStream
		nextPut: $<;
		display: anStPrimitiveNode selector;
		nextPut: $>.
	self newLine!

visitArrayNode: anArrayNode
	self bracketWith: '{}' around: [ self formatArray: anArrayNode ]!

visitExternalArgTypeNode: anStExternalArgTypeNode
	| typeOrdinal |
	typeOrdinal := anStExternalArgTypeNode typeOrdinal.
	codeStream
		nextPutAll: ( ExternalDescriptor nameOf: typeOrdinal type: anStExternalArgTypeNode structClass ).
	anStExternalArgTypeNode indirections timesRepeat: [ codeStream nextPut: $* ]!

visitExternalCallNode: aStExternalCallNode
	codeStream nextPut: $<.
	aStExternalCallNode isOverlapped ifTrue: [ codeStream nextPutAll: 'overlap ' ].
	aStExternalCallNode isVirtual ifTrue: [ codeStream nextPutAll: 'virtual ' ].
	codeStream
		nextPutAll: ( ExternalDescriptor nameOfConvention: aStExternalCallNode callingConvention );
		space.
	self visitNode: aStExternalCallNode returnType.
	codeStream space.
	self formatExternalCallName: aStExternalCallNode.
	aStExternalCallNode argumentTypes do: 
			[ :each |
			codeStream space.
			self visitNode: each ].
	codeStream nextPut: $>.
	self newLine!

visitMethodNode: aMethodNode
	self formatMethodPatternFor: aMethodNode.
	self formatMethodBodyFor: aMethodNode!

visitPrimitiveNode: anStPrimitiveNode
	codeStream
		nextPutAll: '<primitive: ';
		print: anStPrimitiveNode primitiveIndex.
	anStPrimitiveNode errorTemp
		ifNotNil: 
			[ :errorTemp |
			codeStream nextPutAll: ' error: '.
			self visitNode: errorTemp ].
	codeStream nextPut: $>.
	self newLine!

visitVariableNode: aVariableNode
	codeStream nextPutAll: aVariableNode name! !

!RBSourceFormatter categoriesForMethods!
bracketWith:around:!helpers!private! !
currentLineLength!accessing!private! !
format:!operations!public! !
formatArray:!private! !
formatExternalCallName:!formatting!private! !
formatMethodBodyFor:!formatting!private! !
formatMethodPatternFor:!formatting!private! !
formatStatementCommentsFor:!formatting!private! !
formatTagFor:!formatting!private! !
indent:!formatting!private! !
indent:around:!formatting!private! !
initialize!initializing!private! !
isLineTooLong:!helpers!private! !
maxLineLength!constants!private! !
newLine!formatting!private! !
space!formatting!private! !
visitAnnotationNode:!public!visitor/double dispatching! !
visitArrayNode:!public!visiting! !
visitExternalArgTypeNode:!public!visitor/double dispatching! !
visitExternalCallNode:!public!visitor/double dispatching! !
visitMethodNode:!public!visitor/double dispatching! !
visitPrimitiveNode:!public!visitor/double dispatching! !
visitVariableNode:!public!visitor/double dispatching! !
!

!RBSourceFormatter class methodsFor!

addSpaceAfterReturn: aString
	"Answer a copy of the Smalltalk source, aString, with a space after each return operator: ^self becomes ^ self.
	Strings, comments and character literals are copied unchanged (so $^ stays as it is), as is a ^ that is already
	followed by white space or ends the source. Spaces are only ever added, so applying this to its own result changes
	nothing."

	| in out |
	in := aString readStream.
	out := aString species writeStream: aString size + ( aString size // 32 ).
	[ in atEnd ] whileFalse:
			[ | ch |
			ch := in next.
			out nextPut: ch.
			ch == $$
				ifTrue:
					[ "A character literal: the character after the $ is copied as it is"
					in atEnd ifFalse: [ out nextPut: in next ] ]
				ifFalse:
					[ ( ch == $' or: [ ch == $" ] )
						ifTrue:
							[ "A string, quoted symbol or comment"
							self copyQuoted: ch from: in to: out ]
						ifFalse: [ ( ch == $^ and: [ in atEnd not and: [ in peek isSeparator not ] ] ) ifTrue: [ out space ] ] ] ].
	^ out contents!

addSpaceInsideBrackets: aString
	"Answer a copy of the Smalltalk source, aString, with a space just inside each pair of parentheses and square
	brackets whose contents are on the same line: (a + b) becomes ( a + b ), [:x | x] becomes [ :x | x ], and literal
	arrays, byte arrays and compile-time constants are treated the same way. Strings, comments and character literals
	are copied unchanged, as are empty pairs, braces, and brackets at the end or start of a line. Spaces are only ever
	added, so applying this to its own result changes nothing."

	| in out prevIsOpener prevIsSpace |
	in := aString readStream.
	out := aString species writeStream: aString size + ( aString size // 8 ).
	"Whether the last token written was a (code) opening bracket, or white space"
	prevIsOpener := false.
	prevIsSpace := true.
	[ in atEnd ] whileFalse:
			[ | ch |
			ch := in next.
			ch == $$
				ifTrue:
					[ "A character literal: the character after the $ is copied as it is"
					out nextPut: ch.
					in atEnd ifFalse: [ out nextPut: in next ].
					prevIsOpener := prevIsSpace := false ]
				ifFalse:
					[ ( ch == $' or: [ ch == $" ] )
						ifTrue:
							[ "A string, quoted symbol or comment"
							out nextPut: ch.
							self copyQuoted: ch from: in to: out.
							prevIsOpener := prevIsSpace := false ]
						ifFalse:
							[ ( ( ch == $) or: [ ch == $] ] ) and: [ ( prevIsOpener or: [ prevIsSpace ] ) not ] )
								ifTrue: [ out space ].
							out nextPut: ch.
							prevIsOpener := ch == $( or: [ ch == $[ ].
							prevIsSpace := ch isSeparator.
							( prevIsOpener and:
									[ in atEnd not and: [ ( in peek isSeparator or: [ in peek == $) or: [ in peek == $] ] ] ) not ] ] )
								ifTrue: [ out space ] ] ] ].
	^ out contents!

copyQuoted: aCharacter from: aReadStream to: aWriteStream
	"Private - Copy the rest of a string, quoted symbol or comment from aReadStream to aWriteStream, up to and including
	the closing quote, aCharacter. In a string a doubled quote is an embedded quote; a comment can't contain its quote."

	[ aReadStream atEnd ] whileFalse:
			[ | ch |
			ch := aReadStream next.
			aWriteStream nextPut: ch.
			ch == aCharacter
				ifTrue:
					[ ( aCharacter == $' and: [ aReadStream peek == $' ] )
						ifTrue: [ aWriteStream nextPut: aReadStream next ]
						ifFalse: [ ^ self ] ] ]!

format: aParseTree
	^ self format: aParseTree withIndents: 0!

format: aParseTree withIndents: anInteger 
	^ ( self new )
		indent: anInteger;
		format: aParseTree!

initialize
	"
		self initialize
	"

	self maxLineLength: 100.
	self periodsAtEndOfMethod: true.
	self spaceInsideBrackets: true.
	self spaceAfterReturn: true!

maxLineLength
	^ MaxLineLength!

maxLineLength: anInteger 
	MaxLineLength := anInteger!

periodsAtEndOfMethod
	"Answer whether the methods should be formatted with a period at the end of the last
	statement in the method or not - syntactically the period is not required, but it makes it
	easier to add new statements at the end of the method."

	^ PeriodsAtEndOfMethod!

periodsAtEndOfMethod: aBoolean
	PeriodsAtEndOfMethod := aBoolean!

spaceAfterReturn
	"Answer whether formatted code gets a space after each return operator, e.g. ^ self (see #addSpaceAfterReturn:)."

	^ SpaceAfterReturn!

spaceAfterReturn: aBoolean
	SpaceAfterReturn := aBoolean!

spaceInsideBrackets
	"Answer whether formatted code gets a space just inside parentheses and square brackets whose contents are on the
	same line, e.g. ( a + b ) and [ :each | each size ] (see #addSpaceInsideBrackets:)."

	^ SpaceInsideBrackets!

spaceInsideBrackets: aBoolean
	SpaceInsideBrackets := aBoolean! !

!RBSourceFormatter class categoriesForMethods!
addSpaceAfterReturn:!public!public interface! !
addSpaceInsideBrackets:!public!public interface! !
copyQuoted:from:to:!helpers!private! !
format:!public!public interface! !
format:withIndents:!public!public interface! !
initialize!initializing!public! !
maxLineLength!public!settings! !
maxLineLength:!public!settings! !
periodsAtEndOfMethod!public! !
periodsAtEndOfMethod:!public! !
spaceAfterReturn!public!settings! !
spaceAfterReturn:!public!settings! !
spaceInsideBrackets!public!settings! !
spaceInsideBrackets:!public!settings! !
!

