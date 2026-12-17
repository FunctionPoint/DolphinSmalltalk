"Filed out from Dolphin Smalltalk"!

RefactoringBrowserTest subclass: #FormatterTest
	instanceVariableNames: 'settings'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

FormatterTest guid: ( GUID fromString: '{9edc9b30-32ca-4970-8068-dd559bb18608}' )!

FormatterTest comment: ''!

!FormatterTest categoriesForClass!Browser-Testing! !

!FormatterTest methodsFor!

runMethodTestFor: method
	| result tree |
	tree := RBParser parseMethod: method.
	result := RBFormatter1 new format: tree.
	self assert: result equals: method!

runTestForPairs: pairs
	pairs do: 
			[ :each |
			| result tree |
			tree := RBParser parseExpression: each first.
			result := RBFormatter1 format: tree.
			self assert: result equals: each last ]!

setUp
	settings := Dictionary new.
	( Array with: RBConfigurableFormatter with: RBSourceFormatter ) 
		do: [ :each | each classPool keysAndValuesDo: [ :key :value | settings at: key put: value ] ].
	RBConfigurableFormatter indentString: ''.
	RBConfigurableFormatter newLinesAfterMethodPattern: 1.
	RBConfigurableFormatter newLinesAfterMethodComment: 1.
	RBConfigurableFormatter newLinesAfterTemporaries: 1.
	RBConfigurableFormatter numberOfArgumentsForMultiLine: 12.
	RBConfigurableFormatter newLineAfterCascade: true.
	RBConfigurableFormatter newLineBeforeFirstKeyword: true.
	RBConfigurableFormatter indentsForKeywords: 1.
	RBConfigurableFormatter newLineBeforeFirstCascade: false.
	RBConfigurableFormatter useTraditionalBinaryPrecedenceForParentheses: true.
	RBConfigurableFormatter maxLineLength: 10000.
	RBConfigurableFormatter periodsAsTerminators: false.
	"The layout tests compare against unspaced source; spacing inside brackets and after returns has its own tests"
	RBSourceFormatter spaceInsideBrackets: false.
	RBSourceFormatter spaceAfterReturn: false!

smokeTestAllMethodsOfHierarchy: baseClass
	baseClass allMethodsDo: 
			[ :each |
			| tree |
			tree := each parseTree.
			self assert: tree equals: ( RBParser parseMethod: ( RBFormatter1 format: tree ) ) ]!

smokeTestForMethodsOfClasses: aCollectionOfClasses
	aCollectionOfClasses do: 
			[ :class |
			class selectors do: 
					[ :sel |
					| tree |
					tree := class parseTreeFor: sel.
					self assert: tree equals: ( RBParser parseMethod: ( RBFormatter1 format: tree ) ) ] ]!

tearDown
	settings 
		keysAndValuesDo: [ :key :value | ( RBFormatter1 bindingFor: key ) value: value ]!

testAllSettingsInitialized
	settings keysAndValuesDo: [ :eachKey :eachValue | self denyIsNil: eachValue ]!

testAssignments
	self runTestForPairs: #( #( 'x := 3' ) #( 'x := y := z' ) #( '(x := y) size' ) )!

testBeginningNewLines
	| result tree method |
	method := 'test\\| x |\\\^self size' withCRs.
	tree := RBParser parseMethod: method.
	RBFormatter1 newLinesAfterMethodPattern: 2.
	RBFormatter1 newLinesAfterTemporaries: 3.
	RBFormatter1 indentString: ''.
	result := RBFormatter1 new format: tree.
	self assert: result equals: method!

testBinaryMessage
	self 
		runTestForPairs: #( #( 'x + y' ) #( 'x + (y + z)' ) #( 'self foo + self bar' ) #( 'x + y + z' ) #( '(x == y) -> (a ++ b)' ) #( '(foo , bar) baz' ) )!

testBlock
	self 
		runTestForPairs: #( #( '[]' ) #( '[x := 3 + 4]' ) #( '[x foo.
b := y + z]' ) #( '[| x y |
x := y]' ) #( '[:x :y | x := y]' ) #( '[:x :y | 
x := y.
y := z]' ) ).
	RBFormatter1 lineUpBlockBrackets: true.
	self 
		runTestForPairs: #( #( '[x := 3 + 4]' ) #( '[
x foo.
b := y + z
]' ) #( '[
| x y |
x := y
]' ) #( '[:x :y | x := y]' ) #( '[
:x :y | 
x := y.
y := z
]' ) ).!

testBlockArguments
	RBFormatter1 indentString: ( String with: Character tab ).
	RBFormatter1 numberOfArgumentsForMultiLine: 2.
	self 
		runTestForPairs: #( ( 'self
	at: 1
	put:
		[self foo: 2.
		z := q]' ) ( 'self
	at: 1
	put: [self foo]' ) )!

testCascadeKeywordMessages
	RBFormatter1 indentString: '	'.
	RBFormatter1 numberOfArgumentsForMultiLine: 2.
	self 
		runTestForPairs: #( #( 'self foo;
	at: 3
		put: 4;
	baz;
	yourself' ) #( 'self bar;
	with: 1
		with: 2
		with: 3' ) )!

testCascadeMessages
	RBFormatter1 indentString: '	'.
	self 
		runTestForPairs: #( #( 'self foo;
	bar;
	baz;
	yourself' ) #( 'self at: 1;
	bar;
	+ 3' ) #( '(self at: 1) bar;
	foo' ) #( 'self at: 1 bar;
	baz' ) ).
	RBFormatter1 newLineBeforeFirstCascade: true.
	self runTestForPairs: #( #( 'self
	foo;
	bar;
	baz;
	yourself' ) )!

testFormatVariable
	#rbFix.	"Remove namespaced static variable test, which is VW specific"
	self runTestForPairs: #( #( 'foo' ) #( 'x' ) )	" #('Core.Object'))"!

testIndent
	| result tree method |
	method := 'test
	^self size'.
	tree := RBParser parseMethod: method.
	RBFormatter1 indentString: ( String with: Character tab ).
	result := RBFormatter1 new format: tree.
	self assert: result equals: method!

testKeywordMessage
	self 
		runTestForPairs: #( #( 'self at: x' ) #( 'self at: x put: y' ) #( 'self at: x + y put: z with: self foo' ) #( 'self at: (self at: foo)' ) #( '(self at: foo) at: foo' ) #( '(self at: foo) + z' ) #( '(self at: foo) size' ) )!

testLiterals
	self runTestForPairs: #( #( '3' ) #( '#foo' ) #( '#(1 #b ''c'' #[12] #())' ) #( '3.0s + 3.0 = 6.0' ) #( '$\x20' ) )!

testLongSelectors
	RBFormatter1 numberOfArgumentsForMultiLine: 2.
	RBFormatter1 indentString: '	'.
	self runMethodTestFor: 'test
	self
		with: #zlogar
		with: 3'.
	RBFormatter1 numberOfArgumentsForMultiLine: 0.
	self runMethodTestFor: 'test
	self
		new'.
	RBFormatter1 newLineBeforeFirstKeyword: false.
	self runMethodTestFor: 'test
	self with: #zlogar
		with: 3'.
	RBFormatter1 indentsForKeywords: 2.
	self runMethodTestFor: 'test
	self with: #zlogar
			with: 3'.!

testMethod
	RBFormatter1 methodSignatureOnMultipleLines: true.
	#( #( 'test
^self size' ) #( '+ anInteger
^self + anInteger' ) #( 'at: anInteger
^5' ) #( 'at: anInteger
| x |
^x + 1' ) #( 'foo
<primitive: 1>
^self error' ) #( 'foo: x
bar: y
baz: z
^self' ) )
		do: 
			[ :each |
			| result tree |
			tree := RBParser parseMethod: each first.
			result := RBFormatter1 format: tree.
			self assert: result equals: each last ]!

testMethodComment
	RBFormatter1 indentString: ( String with: Character tab ).
	RBFormatter1 newLinesAfterMethodComment: 2.
	#( #( 'test
	"Test Comment"

	^self size' ) #( 'test
	self foo.	"Comment 1"
	self bar	"Comment 2"' ) )
		do: 
			[ :each |
			| result tree |
			tree := RBParser parseMethod: each first.
			result := RBFormatter1 format: tree.
			self assert: result equals: each last ]!

testNoNewlineCascadeMessages
	RBFormatter1 newLineAfterCascade: false.
	self 
		runTestForPairs: #( #( 'self foo; bar; baz; yourself' ) #( 'self at: 1; bar; + 3' ) #( '(self at: 1) bar; foo' ) #( 'self at: 1 bar; baz' ) )!

testPeriodTerminators
	RBConfigurableFormatter indentString: ( String with: Character tab ).
	RBConfigurableFormatter numberOfArgumentsForMultiLine: 2.
	RBConfigurableFormatter periodsAsTerminators: true.
	self 
		runTestForPairs: #( #( 'self foo.
self
	at: 1
	put:
		[self foo: 2.
		z := q.].' ) #( 'self yourself.
^self
	at: 1
	put: [self foo.].' ) ).
	RBConfigurableFormatter
		periodsAsTerminators: false;
		periodsAtEndOfBlock: true.
	self 
		runTestForPairs: #( #( 'self foo.
self
	at: 1
	put:
		[self foo: 2.
		z := q.]' ) #( 'self yourself.
^self
	at: 1
	put: [self foo.]' ) ).
	RBConfigurableFormatter
		periodsAsTerminators: false;
		periodsAtEndOfMethod: true.
	self 
		runTestForPairs: #( #( 'self foo.
self
	at: 1
	put:
		[self foo: 2.
		z := q].' ) #( 'self yourself.
^self
	at: 1
	put: [self foo].' ) )!

testReturn
	self runTestForPairs: #( ( '^5' ) )!

testSequence
	self 
		runTestForPairs: #( #( 'self foo.
self at: 1.
x := 3 + 4' ) #( '| x y |
x := y + 3.
^x' ) )!

testSmokeTest
	self smokeTestAllMethodsOfHierarchy: Refactoring!

testSpaceAfterReturn
	"The return spacing pass on its own: each pair is source and expected result. A second pass must change nothing."

	| crlf |
	#( #( '^self' '^ self' ) #( '^ self' '^ self' ) #( '[^x]' '[^ x]' ) #( 'x ifTrue: [^1] ifFalse: [^2]' 'x ifTrue: [^ 1] ifFalse: [^ 2]' ) #( '^(a + b)' '^ (a + b)' ) #( '^#(1)' '^ #(1)' ) #( '''^x'' "^y" #''^z''' '''^x'' "^y" #''^z''' ) #( 'x = $^' 'x = $^' ) #( '$^ , ^x' '$^ , ^ x' ) #( '''it''''s ^x'' ^y' '''it''''s ^x'' ^ y' ) #( '^' '^' ) )
		do:
			[ :each |
			| result |
			result := RBSourceFormatter addSpaceAfterReturn: each first.
			self assert: result equals: each last.
			self assert: ( RBSourceFormatter addSpaceAfterReturn: result ) equals: result ].
	"A return at the end of a line keeps its line break"
	crlf := String lineDelimiter.
	self assert: ( RBSourceFormatter addSpaceAfterReturn: '^' , crlf , '	x' ) equals: '^' , crlf , '	x'!

testSpaceAfterReturnDefault
	"A space after a return is the default for new images: the formatter's class initialization, run when the package is loaded, turns it on (#tearDown restores the settings)"

	RBSourceFormatter spaceAfterReturn: false.
	RBSourceFormatter initialize.
	self assert: RBSourceFormatter spaceAfterReturn.
	self assert: ( RBFormatter format: ( RBParser parseExpression: '^(a + b) * #(1 2) size' ) )
		equals: '^ ( a + b ) * #( 1 2 ) size'!

testSpaceAfterReturnSetting
	"The formatter applies the spacing only when the setting is on, independently of the spacing inside brackets"

	| tree |
	tree := RBParser parseExpression: '^(a + b) size'.
	self assert: ( RBFormatter1 format: tree ) equals: '^(a + b) size'.
	RBSourceFormatter spaceAfterReturn: true.
	self assert: ( RBFormatter1 format: tree ) equals: '^ (a + b) size'.
	RBSourceFormatter spaceInsideBrackets: true.
	self assert: ( RBFormatter format: tree ) equals: '^ ( a + b ) size'!

testSpaceInsideBrackets
	"The spacing pass on its own: each pair is source and expected result. A second pass must change nothing."

	| crlf |
	#( #( '(a + b) * c' '( a + b ) * c' ) #( '[:x | x]' '[ :x | x ]' ) #( '[^self]' '[ ^self ]' ) #( '#(1 #(2)) , #[1 2]' '#( 1 #( 2 ) ) , #[ 1 2 ]' ) #( '##(1 + 2)' '##( 1 + 2 )' ) #( '() [] {1. 2}' '() [] {1. 2}' ) #( '''(a)'' "(b)" #''(c)''' '''(a)'' "(b)" #''(c)''' ) #( '(x = $( or: [x = $]])' '( x = $( or: [ x = $] ] )' ) #( '[x = $ ]' '[ x = $  ]' ) #( '( a )' '( a )' ) #( '''it''''s (x)'' (y)' '''it''''s (x)'' ( y )' ) )
		do:
			[ :each |
			| result |
			result := RBSourceFormatter addSpaceInsideBrackets: each first.
			self assert: result equals: each last.
			self assert: ( RBSourceFormatter addSpaceInsideBrackets: result ) equals: result ].
	"Contents that start or end on another line get no space on that side"
	crlf := String lineDelimiter.
	self assert: ( RBSourceFormatter addSpaceInsideBrackets: 'x := (' , crlf , '	a + b)' )
		equals: 'x := (' , crlf , '	a + b )'.
	self assert: ( RBSourceFormatter addSpaceInsideBrackets: '[:x |' , crlf , '	x' , crlf , ']' )
		equals: '[ :x |' , crlf , '	x' , crlf , ']'!

testSpaceInsideBracketsDefault
	"A space inside brackets is the default for new images: the formatter's class initialization, run when the package is loaded, turns it on (#tearDown restores the settings)"

	RBSourceFormatter spaceInsideBrackets: false.
	RBSourceFormatter initialize.
	self assert: RBSourceFormatter spaceInsideBrackets.
	self assert: ( RBFormatter format: ( RBParser parseExpression: '(a + b) * #(1 2) size' ) )
		equals: '( a + b ) * #( 1 2 ) size'!

testSpaceInsideBracketsSetting
	"The formatter applies the spacing only when the setting is on"

	| tree |
	tree := RBParser parseExpression: '(a + b) * #(1 2) size'.
	self assert: ( RBFormatter1 format: tree ) equals: '(a + b) * #(1 2) size'.
	RBSourceFormatter spaceInsideBrackets: true.
	self assert: ( RBFormatter1 format: tree ) equals: '( a + b ) * #( 1 2 ) size'.
	self assert: ( RBFormatter format: tree ) equals: '( a + b ) * #( 1 2 ) size'!

testUnaryMessage
	self runTestForPairs: #( #( 'self halt' ) #( 'self halt halt' ) )! !

!FormatterTest categoriesForMethods!
runMethodTestFor:!private! !
runTestForPairs:!private! !
setUp!public!running! !
smokeTestAllMethodsOfHierarchy:!public!tests! !
smokeTestForMethodsOfClasses:!helpers!private! !
tearDown!public!running! !
testAllSettingsInitialized!public!unit tests! !
testAssignments!public!tests! !
testBeginningNewLines!public!tests! !
testBinaryMessage!public!tests! !
testBlock!public!tests! !
testBlockArguments!public!tests! !
testCascadeKeywordMessages!public!tests! !
testCascadeMessages!public!tests! !
testFormatVariable!public!tests! !
testIndent!public!tests! !
testKeywordMessage!public!tests! !
testLiterals!public!tests! !
testLongSelectors!public!tests! !
testMethod!public!tests! !
testMethodComment!public!tests! !
testNoNewlineCascadeMessages!public!tests! !
testPeriodTerminators!public! !
testReturn!public!tests! !
testSequence!public!tests! !
testSmokeTest!public!tests! !
testSpaceAfterReturn!public!tests! !
testSpaceAfterReturnDefault!public!tests! !
testSpaceAfterReturnSetting!public!tests! !
testSpaceInsideBrackets!public!tests! !
testSpaceInsideBracketsDefault!public!tests! !
testSpaceInsideBracketsSetting!public!tests! !
testUnaryMessage!public!tests! !
!

