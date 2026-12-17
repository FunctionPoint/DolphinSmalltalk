"Load in the tests for Dolphin Smalltalk and run them,"
( Package manager includesPackageNamed: 'Dolphin Base Tests' ) ifFalse: [
	SourceManager default fileIn: 'Image\RegressionTestsLoad.st' ]!

[ | results |
results := SmalltalkSystem current runRegressionTests.
SessionManager current quit: results failureCount+results errorCount ] postToInputQueue !
