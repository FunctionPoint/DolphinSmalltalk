"Filed out from Dolphin Smalltalk"!

DolphinTest subclass: #SessionManagerTest
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

SessionManagerTest guid: ( GUID fromString: '{06f1fe94-5aa1-43f9-9d5c-1d4de4f5b519}' )!

SessionManagerTest comment: ''!

!SessionManagerTest categoriesForClass!Unclassified! !

!SessionManagerTest methodsFor!

testComputerName
	"Assumes that getenv: is working"

	| actual |
	actual := SessionManager current getenv: 'COMPUTERNAME'.
	self assert: ( actual sameAs: SessionManager current computerName )!

testDocumentsDirectory
	self assert: ( File isDirectory: SessionManager current documentsDirectory )!

testGetEnv
	| actual |
	actual := SessionManager current getenv: 'SystemRoot'.
	self assert: ( File isDirectory: actual ).
	self assert: ( File exists: ( File composePath: actual subPath: 'win.ini' ) )!

testRuntimeArgumentsFrom
	"To an application the image file is the program, and the arguments that follow are its own."

	| session |
	session := SessionManager current.
	#( #( #( 'Dolphin.exe' 'App.img' ) #( 'App.img' ) ) #( #( 'Dolphin.exe' 'App.img' 'a.txt' '-x' ) #( 'App.img' 'a.txt' '-x' ) ) #( #( 'Dolphin.exe' '-q' '/x' 'App.img' 'a.txt' ) #( 'App.img' '-q' '/x' 'a.txt' ) ) ) 
		do: [ :each | self assert: ( session runtimeArgumentsFrom: each first ) equals: each last ].
	"With no image argument, the VM opens its default image"
	self assert: ( session runtimeArgumentsFrom: #( 'Dolphin.exe' '-q' ) ) equals: {session imageFileName. '-q'}!

testSystemDirectory
	| actual |
	actual := SessionManager current systemDirectory.
	self assert: ( File isDirectory: actual ).
	self assert: ( KernelLibrary default fileName asUppercase beginsWith: actual asUppercase )!

testUsername
	"Assumes that getenv: is working"

	| actual |
	actual := SessionManager current getenv: 'USERNAME'.
	self assert: ( actual sameAs: SessionManager current userName )!

testWindowsDirectory
	| windows actual |
	windows := 'C:\WINDOWS'.
	actual := SessionManager current windowsDirectory.
	self assert: ( File isDirectory: actual ).
	self assert: ( actual sameAs: windows )! !

!SessionManagerTest categoriesForMethods!
testComputerName!public!unit tests! !
testDocumentsDirectory!public!unit tests! !
testGetEnv!public!unit tests! !
testRuntimeArgumentsFrom!public!unit tests! !
testSystemDirectory!public!unit tests! !
testUsername!public!unit tests! !
testWindowsDirectory!public!unit tests! !
!

