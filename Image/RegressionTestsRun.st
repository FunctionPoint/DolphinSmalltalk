"Run the tests of Dolphin Smalltalk, which the image holds"
[ | results |
results := SmalltalkSystem current runRegressionTests.
SessionManager current quit: results failureCount+results errorCount ] postToInputQueue !
