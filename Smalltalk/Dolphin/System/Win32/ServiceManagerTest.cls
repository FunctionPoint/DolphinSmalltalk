"Filed out from Dolphin Smalltalk"!

DolphinTest subclass: #ServiceManagerTest
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ServiceManagerTest guid: ( GUID fromString: '{b70306c4-3e69-454f-9609-3f5d6435fb24}' )!

ServiceManagerTest comment: ''!

!ServiceManagerTest categoriesForClass!Unclassified! !

!ServiceManagerTest methodsFor!

testServiceNames
	"The service control manager itself needs the RPC service, so that is always there and running."

	| names |
	names := AdvApiLibrary default win32ServiceNames.
	self assert: ( names anySatisfy: [ :each | each sameAs: 'RpcSs' ] ).
	self assert: AdvApiLibrary default allServiceNames size > names size!

testServiceState
	"RpcSs is a protected service, which can't be opened for general read access."

	self assert: ( AdvApiLibrary default getServiceState: 'RpcSs' ) equals: #running.
	self assert: ( AdvApiLibrary default isServiceRunning: 'RpcSs' ).
	self assert: ( AdvApiLibrary default getServiceState: 'No such service' ) equals: #unknown.
	self deny: ( AdvApiLibrary default isServiceRunning: 'No such service' )!

testServiceStatii
	| statii status |
	statii := AdvApiLibrary default win32ServiceStatii.
	MemoryManager current collectGarbage.
	status := statii at: ( statii keys detect: [ :each | each sameAs: 'RpcSs' ] ).
	self assert: status currentState equals: #running.
	self assert: status dwProcessId > 0!

testStructureSizes
	self assert: ENUM_SERVICE_STATUS_PROCESS byteSize equals: 56.
	self assert: SERVICE_STATUS_PROCESS byteSize equals: 36! !

!ServiceManagerTest categoriesForMethods!
testServiceNames!public!unit tests! !
testServiceState!public!unit tests! !
testServiceStatii!public!unit tests! !
testStructureSizes!public!unit tests! !
!

