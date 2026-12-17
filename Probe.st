"Probe harness, filed in by Probe.cmd. Evaluates the chunks of the script named by DOLPHIN_PROBE_SCRIPT one at a time
and writes what happens to the file named by DOLPHIN_PROBE_OUT: compile errors and unhandled errors are reported there
(not to the hidden Transcript), and the image always quits. Probe scripts write their own output to the global Probe
(a write stream on that file). Load a package in one chunk and use its classes in the next: each chunk is compiled
just before it runs, so a class that a chunk installs isn't known when that same chunk is compiled. A watchdog quits
the image after DOLPHIN_PROBE_TIMEOUT seconds (default 300)."

| env out text chunks buf in failures timeout |
env := SessionManager current.
out := FileStream write: ( env getenv: 'DOLPHIN_PROBE_OUT' ).
Smalltalk at: #Probe put: out.
timeout := ( env getenv: 'DOLPHIN_PROBE_TIMEOUT' ) ifNil: [ 300 ] ifNotNil: [ :t | Integer readFrom: t readStream ].
[ ( Delay forSeconds: timeout ) wait.
out
	nextPutAll: 'TIMEOUT: probe still running after ';
	print: timeout;
	nextPutAll: ' seconds';
	cr;
	flush.
env primQuit: 98 ] forkAt: Processor highIOPriority.
failures := 0.

[ text := ( FileStream read: ( env getenv: 'DOLPHIN_PROBE_SCRIPT' ) text: true ) contents.
"Split into chunks: a single chunk marker ends a chunk, a doubled one is an escaped marker character"
chunks := OrderedCollection new.
buf := String writeStream.
in := text readStream.
[ in atEnd ] whileFalse:
		[ | ch |
		ch := in next.
		ch == $!!
			ifTrue:
				[ ( in peekFor: $!! )
					ifTrue: [ buf nextPut: $!! ]
					ifFalse:
						[ chunks add: buf contents.
						buf := String writeStream ] ]
			ifFalse: [ buf nextPut: ch ] ].
buf contents trimBlanks isEmpty ifFalse: [ chunks add: buf contents ].
chunks keysAndValuesDo:
		[ :i :chunk |
		chunk trimBlanks isEmpty
			ifFalse:
				[
				[ | method |
				"Compile first, reporting only this chunk's own compile errors (tests that compile bad code on purpose
				raise compiler notifications too, while the chunk runs)"
				method := 
						[
						[ ( Compiler
							compileForEvaluation: chunk
							in: UndefinedObject
							evaluationPools: nil
							flags: 0 ) method ]
								on: CompilerErrorNotification
								do: 
									[ :e |
									out
										nextPutAll: 'COMPILE ERROR in chunk ';
										print: i;
										nextPutAll: ', line ';
										print: e line;
										nextPutAll: ': ';
										nextPutAll: e errorMessage;
										cr.
									e resume: nil ] ]
								on: CompilerWarningNotification , CompilerInfoNotification
								do: [ :e | e resume: nil ].
				method isNil
					ifTrue: [ failures := failures + 1 ]
					ifFalse: [ method value: nil withArguments: #() ] ]
						on: Error
						do: 
							[ :e |
							failures := failures + 1.
							out
								nextPutAll: 'ERROR in chunk ';
								print: i;
								nextPutAll: ': '.
							e printTraceOn: out depth: 12.
							out cr.
							e return: nil ].
				out flush ] ] ]
		on: Error
		do:
			[ :e |
			failures := failures + 1.
			out
				nextPutAll: 'PROBE HARNESS ERROR: ';
				nextPutAll: e class name;
				nextPutAll: ' - ';
				nextPutAll: e description;
				cr.
			e return: nil ].
out close.
env quit: ( failures min: 1 )!

"Safety net: reached even if the chunk above doesn't compile."
SessionManager current quit: 99!
