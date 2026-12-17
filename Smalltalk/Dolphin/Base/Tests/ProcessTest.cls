"Filed out from Dolphin Smalltalk"!

DolphinTest subclass: #ProcessTest
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ProcessTest guid: ( GUID fromString: '{3601a8c6-de0f-4218-a7df-40838259fc47}' )!

ProcessTest comment: ''!

!ProcessTest categoriesForClass!Unclassified! !

!ProcessTest methodsFor!

assertBlock: copyBlockClosure in: copyProcess2 isCopyOf: srcBlockClosure in: sourceProcess2 visited: anIdentitySet
	( anIdentitySet includes: copyBlockClosure ) ifTrue: [ ^true ].
	anIdentitySet add: copyBlockClosure.
	self assert: copyBlockClosure isKindOf: BlockClosure.
	self assert: srcBlockClosure isKindOf: BlockClosure.
	srcBlockClosure isClean
		ifTrue: [ self assert: copyBlockClosure identicalTo: srcBlockClosure ]
		ifFalse: 
			[ self deny: copyBlockClosure identicalTo: srcBlockClosure.
			self assert: copyBlockClosure initialIP equals: srcBlockClosure initialIP.
			self assert: copyBlockClosure method identicalTo: srcBlockClosure method.
			self assert: copyBlockClosure argumentCount identicalTo: srcBlockClosure argumentCount.
			self
				assert: ( ( copyBlockClosure outer isNil and: [ srcBlockClosure outer isNil ] ) or: 
							[ | copyOuter srcOuter |
							copyOuter := copyBlockClosure outer.
							srcOuter := srcBlockClosure outer.
							self
								assertOuterContext: copyOuter
								in: copyProcess2
								isCopyOf: srcOuter
								in: sourceProcess2
								visited: anIdentitySet ] ) ].
	^true!

assertContext: copyContext in: copyProcess2 isCopyOf: srcContext in: sourceProcess2 visited: anIdentitySet
	( anIdentitySet includes: copyContext ) ifTrue: [ ^true ].
	anIdentitySet add: copyContext.
	self assert: copyContext isKindOf: self methodContextClass.
	self assert: srcContext isKindOf: self methodContextClass.
	self deny: copyContext identicalTo: srcContext.
	"The outer of a method's context is the index of the method's frame, which is the same in both stacks"
	srcContext outer isInteger
		ifTrue: [ self assert: copyContext outer equals: srcContext outer ]
		ifFalse: [ self deny: copyContext outer identicalTo: srcContext outer ].
	self assert: copyContext size equals: srcContext size.
	1 to: copyContext size
		do: 
			[ :i |
			self
				assertObject: ( copyContext at: i )
				in: copyProcess2
				isOrIsCopyOf: ( srcContext at: i )
				in: sourceProcess2
				visited: anIdentitySet ].
	^true!

assertDisparateEnvironments: copyProcess2 source: sourceProcess2
	| sourceHandlers env |
	sourceHandlers := OrderedCollection new.
	env := sourceProcess2 exceptionEnvironment.
	[ env isNil ] whileFalse: 
			[ sourceHandlers add: env.
			env := env outer ].
	env := copyProcess2 exceptionEnvironment.
	[ env isNil ] whileFalse: 
			[ self deny: ( sourceHandlers identityIncludes: env ) description: 'Handler was not copied'.
			env := env outer ]!

assertExceptionHandler: copyExceptionHandler in: copyProcess2 isCopyOf: srcExceptionHandler in: sourceProcess2 visited: anIdentitySet
	( anIdentitySet includes: copyExceptionHandler ) ifTrue: [ ^true ].
	anIdentitySet add: copyExceptionHandler.
	self
		assert: ( ( copyExceptionHandler outer isNil and: [ srcExceptionHandler outer isNil ] ) or: 
					[ self
						assertExceptionHandler: copyExceptionHandler outer
						in: copyProcess2
						isCopyOf: srcExceptionHandler outer
						in: sourceProcess2
						visited: anIdentitySet ] ).
	self
		assertBlock: ( copyExceptionHandler instVarNamed: 'protectedBlock' )
		in: copyProcess2
		isCopyOf: ( srcExceptionHandler instVarNamed: 'protectedBlock' )
		in: sourceProcess2
		visited: anIdentitySet.
	self
		assertBlock: ( copyExceptionHandler instVarNamed: 'returnContinuation' )
		in: copyProcess2
		isCopyOf: ( srcExceptionHandler instVarNamed: 'returnContinuation' )
		in: sourceProcess2
		visited: anIdentitySet.
	( srcExceptionHandler isKindOf: ExceptionHandlerSet )
		ifTrue: 
			[ | copyHandlers srcHandlers |
			self deny: copyExceptionHandler identicalTo: srcExceptionHandler.
			self assert: copyExceptionHandler isKindOf: ExceptionHandlerSet.
			srcHandlers := srcExceptionHandler instVarNamed: 'handlers'.
			copyHandlers := copyExceptionHandler instVarNamed: 'handlers'.
			1 to: copyHandlers size
				by: 2
				do: 
					[ :i |
					self assert: ( copyHandlers at: i ) identicalTo: ( srcHandlers at: i ).
					self
						assertBlock: ( copyHandlers at: i + 1 )
						in: copyProcess2
						isCopyOf: ( srcHandlers at: i + 1 )
						in: sourceProcess2
						visited: anIdentitySet ] ]
		ifFalse: 
			[ self assert: copyExceptionHandler isKindOf: ExceptionHandler.
			self
				assertBlock: ( copyExceptionHandler instVarNamed: 'handler' )
				in: copyProcess2
				isCopyOf: ( srcExceptionHandler instVarNamed: 'handler' )
				in: sourceProcess2
				visited: anIdentitySet.
			self
				assertObject: ( copyExceptionHandler instVarNamed: 'selector' )
				in: copyProcess2
				isOrIsCopyOf: ( srcExceptionHandler instVarNamed: 'selector' )
				in: sourceProcess2
				visited: anIdentitySet ].
	^true!

assertObject: copyArg in: copyProcess2 isOrIsCopyOf: srcArg in: sourceProcess2 visited: anIdentitySet 
	| class |
	class := srcArg class.
	class == BlockClosure 
		ifTrue: 
			[ ^self 
				assertBlock: copyArg
				in: copyProcess2
				isCopyOf: srcArg
				in: sourceProcess2
				visited: anIdentitySet ].
	class == self methodContextClass 
		ifTrue: 
			[ ^self 
				assertContext: copyArg
				in: copyProcess2
				isCopyOf: srcArg
				in: sourceProcess2
				visited: anIdentitySet ].
	( class inheritsFrom: ExceptionHandlerAbstract ) 
		ifTrue: 
			[ ^self 
				assertExceptionHandler: copyArg
				in: copyProcess2
				isCopyOf: srcArg
				in: sourceProcess2
				visited: anIdentitySet ].
	self 
		assert: ( ( copyArg == copyProcess2 and: [ srcArg == sourceProcess2 ] ) or: [ copyArg == srcArg ] )!

assertOuterContext: copyOuter in: copyProcess2 isCopyOf: srcOuter in: sourceProcess2 visited: anIdentitySet 
	^copyOuter class == BlockClosure 
		ifTrue: 
			[ self 
				assertBlock: copyOuter
				in: copyProcess2
				isCopyOf: srcOuter
				in: sourceProcess2
				visited: anIdentitySet ]
		ifFalse: 
			[ self 
				assertContext: copyOuter
				in: copyProcess2
				isCopyOf: srcOuter
				in: sourceProcess2
				visited: anIdentitySet ]!

assertProcess: copyProcess2 copiedCorrectlyFrom: sourceProcess2 below: aStackFrame 
	| copyTopFrame srcTopFrame |
	srcTopFrame := aStackFrame ifNil: [ sourceProcess2 topFrame ].
	copyTopFrame := copyProcess2 topFrame.
	self assertStack: copyTopFrame copiedCorrectlyFrom: srcTopFrame!

assertStack: copyTopFrame copiedCorrectlyFrom: srcTopFrame 
	| srcFrame visited copyFrame |
	srcFrame := srcTopFrame.
	copyFrame := copyTopFrame.
	visited := IdentitySet new.
	[ srcFrame isNil ] whileFalse: 
			[ self 
				assertStackFrame: copyFrame
				isCopyOf: srcFrame
				visited: visited.
			srcFrame := srcFrame sender.
			copyFrame := copyFrame sender ].
	self assertDisparateEnvironments: copyTopFrame process source: srcTopFrame process!

assertStackFrame: copyFrame isCopyOf: srcFrame visited: anIdentitySet
	self assert: copyFrame asInteger equals: srcFrame asInteger.
	self assert: copyFrame sp equals: srcFrame sp.
	self assert: copyFrame bp equals: srcFrame bp.
	self assert: copyFrame ip equals: srcFrame ip.
	self assert: copyFrame method identicalTo: srcFrame method.
	self
		assertObject: copyFrame receiver
		in: copyFrame process
		isOrIsCopyOf: srcFrame receiver
		in: srcFrame process
		visited: anIdentitySet.
	self assert: copyFrame argumentCount equals: srcFrame argumentCount.
	1 to: copyFrame argumentCount
		do: 
			[ :i |
			self
				assertObject: ( copyFrame argAt: i )
				in: copyFrame process
				isOrIsCopyOf: ( srcFrame argAt: i )
				in: srcFrame process
				visited: anIdentitySet ]!

forkNested: s
	| x |
	x := 0.
	^
	[ [ s wait ] value.
	x := x + 1 ] forkAt: Processor userInterruptPriority!

forkWaiterOn: s sharing: anIdentityDictionary
	| x |
	x := 0.
	^
	[ s wait.
	x := x + 1.
	anIdentityDictionary at: #state put: ( anIdentityDictionary at: #state ) + 1 ] 
			forkAt: Processor userInterruptPriority!

recurse: anInteger evaluate: aBlock
	"Private - Evaluate the block with at least anInteger frames below it on the stack."

	^anInteger == 0 ifTrue: [ aBlock value ] ifFalse: [ self recurse: anInteger - 1 evaluate: aBlock ]!

returnFromBlockPassedTo: aMonadicValuable
	"Private - Pass a block with a ^-return from this method to the argument, and answer #normal if it isn't evaluated, or can't return."

	aMonadicValuable value: [ ^#returned ].
	^#normal!

testAsStackPointer
	{0 -> 0.
		-1 -> -1.
		SmallInteger maximum -> SmallInteger maximum.
		SmallInteger minimum -> SmallInteger minimum.
		SmallInteger maximum + 1 -> ( ( SmallInteger maximum + 1 ) bitInvert + 1 ).
		SmallInteger minimum - 1 -> ( ( SmallInteger minimum - 1 ) bitInvert - 1 ).
		16rFFFFFFFF // 2 -> -1} do: [ :pair | self assert: pair key asStackPointer equals: pair value ]!

testCopy
	| sem shared |
	sem := Semaphore new.
	shared := IdentityDictionary with: #state -> 0.
	shared at: #sourceProcess put: ( self forkWaiterOn: sem sharing: shared ).
	Processor sleep: 1 milliseconds.
	shared at: #copyProcess put: ( shared at: #sourceProcess ) copy.
	"	Transcript
		print: Processor activeProcess id;
		display: ': ';
		print: copyProcess;
		display: ' in ';
		display: copyProcess suspendedFrame;
		cr.
"
	self
		assertProcess: ( shared at: #copyProcess )
		copiedCorrectlyFrom: ( shared at: #sourceProcess )
		below: nil.
	self assert: ( shared at: #state ) identicalTo: 0.
	sem signal.
	self assert: ( shared at: #state ) identicalTo: 1.
	( shared at: #copyProcess ) resume.
	self assert: ( shared at: #state ) identicalTo: 2!

testCopyNestedBlocks
	| sem sourceProcess copyProcess |
	sem := Semaphore new.
	sourceProcess := self forkNested: sem.
	copyProcess := sourceProcess copy.
	self assert: copyProcess state identicalTo: #suspended.
	self
		assertProcess: copyProcess
		copiedCorrectlyFrom: sourceProcess
		below: nil!

testCopyWhileUnwinding
	| sem shared err |
	shared := SharedIdentityDictionary with: #state -> 1.
	sem := Semaphore new.
	err := Signal description: 'test'.
	
	[
	[
	[ shared at: #state put: 2.
	err signal ] ensure: 
				[ shared at: #copyProcess put: Processor activeProcess copy.
				shared at: #state put: ( shared at: #state ) + 1.
				sem signal ] ]
			on: err
			do: [ :ex | shared at: #state put: ( shared at: #state ) + 1 ] ]
			forkAt: 3.
	self assert: ( shared at: #state ) equals: 1.
	sem wait.
	self assert: ( shared at: #state ) equals: 4.
	( shared at: #copyProcess ) resume.
	sem wait.
	self assert: ( shared at: #state ) equals: 5!

testForkedBlockHomeFrame
	"Bug #52 - access to out-of-proc home frame, e.g. when debugging ProgressDialog operation block"

	[ self assertIsNil: Processor activeProcess topFrame homeFrame ] fork.
	Processor sleep: 10 milliseconds!

testHomeFrameInOtherProcess
	"The home method of a block that runs in another process is not on that process' stack, whatever is there at the index of its frame."

	"The index may be that of any slot of a frame there. Each element of a brace array is left on the stack while the
	next is evaluated, so the home method's frame is one slot further on every time."
	{self verifyHomeFrameInOtherProcess.
		self verifyHomeFrameInOtherProcess.
		self verifyHomeFrameInOtherProcess.
		self verifyHomeFrameInOtherProcess.
		self verifyHomeFrameInOtherProcess.
		self verifyHomeFrameInOtherProcess.
		self verifyHomeFrameInOtherProcess.
		self verifyHomeFrameInOtherProcess.
		self verifyHomeFrameInOtherProcess.
		self verifyHomeFrameInOtherProcess.
		self verifyHomeFrameInOtherProcess.
		self verifyHomeFrameInOtherProcess}!

testLargeAddress
	"A Process, its stack and its copies can be anywhere in the 64-bit address space, as places in the stack are held as indices, not addresses."

	| sem1 sem2 proc value copy1 copy2 verify expected |
	self skipUnless: [ Processor activeProcess yourAddress > 16rFFFFFFFF ].
	sem1 := Semaphore new.
	sem2 := Semaphore new.
	value := {nil}.
	proc := 
			[ | result |
			sem1 wait.
			result := 200 factorial.
			value at: 1 put: result.
			sem2 signal ]
					fork.
	verify := 
			[ :each |
			| frame |
			self assert: each yourAddress > 16rFFFFFFFF.
			self assert: each basicSuspendedFrame class equals: SmallInteger.
			frame := each topFrame.
			self assert: frame sp class equals: SmallInteger.
			self assert: frame bp class equals: SmallInteger.
			self assert: frame basicSender class equals: SmallInteger ].
	verify value: proc.
	copy1 := proc copy.
	verify value: copy1.
	MemoryManager current
		collectGarbage;
		administerLastRites.
	copy2 := proc copy.
	verify value: copy2.
	expected := 200 factorial.
	sem1 signal.
	sem2 wait.
	self assert: value first equals: expected.
	{copy1. copy2} do: 
			[ :each |
			value at: 1 put: nil.
			sem1 signal.
			each resume.
			sem2 wait.
			self assert: value first equals: expected ]!

testOverlappedErrno
	self assert: ( CRTLibrary nonblocking chmod: '' pmode: 0 ) < 0.
	self assert: Processor activeProcess errno equals: 2!

testOverlappedLastError
	| temp1 temp2 |
	KernelLibrary default setLastError: 0.
	self assert: KernelLibrary default getLastError equals: 0.
	KernelLibrary default threadSetLastError: 0.
	self assert: KernelLibrary default threadGetLastError equals: 0.
	temp1 := File temporaryFilename.
	temp2 := File temporaryFilename.
	File
		delete: temp1;
		delete: temp2.
	self
		should: [ File copy: temp1 to: temp2 ]
		raise: Win32Error
		matching: [ :ex | ex statusCode = 2 ].
	self assert: Processor activeProcess lastError equals: 2.
	self assert: KernelLibrary default getLastError equals: 0.
	self assert: KernelLibrary default threadGetLastError equals: 2!

testReturnInOtherProcess
	"A ^-return from a block that runs in another process than its home method must be refused, although that process' stack has something at the index of the home method's frame."

	| sem result answer |
	sem := Semaphore new.
	answer := self returnFromBlockPassedTo: 
					[ :block |
					
					[ self recurse: 1000
						evaluate: [ result := [ block value ] on: CannotReturnError do: [ :ex | ex return: #cannotReturn ] ].
					sem signal ]
							fork.
					sem wait ].
	self assert: result identicalTo: #cannotReturn.
	self assert: answer identicalTo: #normal.
	self assert: ( self returnFromBlockPassedTo: [ :block | self recurse: 10 evaluate: block ] )
		identicalTo: #returned!

testSchedulerTermination
	| process sema gotHere sema2 |
	gotHere := false.
	sema := Semaphore new.
	sema2 := Semaphore new.
	process := 
			[ sema signal.
			sema2 wait.
			"will be suspended here"
			gotHere := true	"e.g., we must *never* get here" ] 
					forkAt: Processor activeProcess priority.
	sema wait.	"until process gets scheduled"
	process terminate.
	sema2 signal.
	Processor yield.	"will give process a chance to continue and
horribly screw up"
	self assert: gotHere not!

testSeparateContexts
	| sem x sourceProcess copyProcess |
	sem := Semaphore new.
	x := 0.
	sourceProcess := 
			[ sem wait.
			x := x + 1 ] forkAt: Processor userInterruptPriority.
	Processor sleep: 1 milliseconds.
	copyProcess := sourceProcess copy.
	self assert: x identicalTo: 0.
	sem signal.
	self assert: x identicalTo: 1.
	copyProcess resume.
	self assert: x identicalTo: 1!

testThisContext
	"thisContext is the index of the active frame in the process' stack."

	| process frame |
	process := Processor activeProcess.
	self assert: thisContext class equals: SmallInteger.
	self assert: ( thisContext between: 1 and: process size ).
	frame := process frameAtIndex: thisContext.
	self assert: frame method identicalTo: self class >> #testThisContext.
	self assert: frame receiver identicalTo: self.
	self assert: frame basicSender equals: frame sender index!

testUnwindFromActiveProcess
	| sema process |
	sema := Semaphore forMutualExclusion.
	self assert: sema excessSignals > 0.
	process := 
			[ sema critical: 
					[ self deny: sema excessSignals > 0.
					Processor activeProcess terminate ] ] 
					forkAt: Processor userInterruptPriority.
	self assert: sema excessSignals > 0!

testUnwindFromForeignProcess
	| sema process |
	sema := Semaphore forMutualExclusion.
	self assert: sema excessSignals > 0.
	process := 
			[ sema critical: 
					[ self deny: sema excessSignals > 0.
					sema wait	"deadlock" ] ] 
					forkAt: Processor userInterruptPriority.
	self deny: sema excessSignals > 0.
	"This is for illustration only - the BlockCannotReturn cannot 
	be handled here (it's truncated already)"
	self shouldnt: [ process terminate ] raise: Error.
	self assert: sema excessSignals > 0!

verifyHomeFrameInOtherProcess
	"Private - Verify that a block of this method has no home frame when it runs in another process."

	| sem home error |
	sem := Semaphore new.
	home := #none.
	error := nil.
	
	[ [ self recurse: 1000 evaluate: [ home := Processor activeProcess topFrame homeFrame ] ]
		on: Error
		do: [ :ex | error := ex ].
	sem signal ]
			fork.
	sem wait.
	self assertIsNil: error.
	self assertIsNil: home! !

!ProcessTest categoriesForMethods!
assertBlock:in:isCopyOf:in:visited:!helpers!private! !
assertContext:in:isCopyOf:in:visited:!helpers!private! !
assertDisparateEnvironments:source:!helpers!private! !
assertExceptionHandler:in:isCopyOf:in:visited:!helpers!private! !
assertObject:in:isOrIsCopyOf:in:visited:!helpers!private! !
assertOuterContext:in:isCopyOf:in:visited:!helpers!private! !
assertProcess:copiedCorrectlyFrom:below:!helpers!private! !
assertStack:copiedCorrectlyFrom:!helpers!private! !
assertStackFrame:isCopyOf:visited:!helpers!private! !
forkNested:!helpers!private! !
forkWaiterOn:sharing:!helpers!private! !
recurse:evaluate:!helpers!private! !
returnFromBlockPassedTo:!helpers!private! !
testAsStackPointer!public!unit tests! !
testCopy!public!unit tests! !
testCopyNestedBlocks!public!unit tests! !
testCopyWhileUnwinding!public!unit tests! !
testForkedBlockHomeFrame!public!unit tests! !
testHomeFrameInOtherProcess!public!unit tests! !
testLargeAddress!public!unit tests! !
testOverlappedErrno!public!unit tests! !
testOverlappedLastError!public!unit tests! !
testReturnInOtherProcess!public!unit tests! !
testSchedulerTermination!public!tests! !
testSeparateContexts!public!unit tests! !
testThisContext!public!unit tests! !
testUnwindFromActiveProcess!public!tests! !
testUnwindFromForeignProcess!public!tests! !
verifyHomeFrameInOtherProcess!helpers!private! !
!

