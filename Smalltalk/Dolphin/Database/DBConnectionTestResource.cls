"Filed out from Dolphin Smalltalk"!

TestResource subclass: #DBConnectionTestResource
	instanceVariableNames: 'connection isAvailable odbcDriver'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

DBConnectionTestResource guid: ( GUID fromString: '{2661c6fe-6796-4f00-a5c4-6ac7f74bb107}' )!

DBConnectionTestResource isAbstract: true!

DBConnectionTestResource comment: 'DBConnectionTestResource is the abstract superclass of the test resources that create the Northwind database in one of the supported database systems.

The user name and password come from environment variables, for example DOLPHIN_TEST_MYSQL_USER and DOLPHIN_TEST_MYSQL_PASSWORD, which Image\TestSettings.cmd sets (see Image\TestSettings.example.cmd). If a password is required but not set, the resource is unavailable and its tests are skipped. The server is deliberately not configurable, because the tests drop the database.

Instance Variables:
	connection	<DBConnection>
	isAvailable	<boolean>
	odbcDriver	<readableString>'!

!DBConnectionTestResource categoriesForClass!Unclassified! !

!DBConnectionTestResource methodsFor!

basicConnection
	^( DBConnection new connectString: self connectString )
		useDriverCompletion: false;
		open;
		yourself!

canConnect
	| cnxn |
	cnxn := self createConnection.
	^[ cnxn notNil ] ensure: [ cnxn close ]!

connect
	connection := self newConnection!

connection
	^connection ifNil: [ connection := self newConnection ]!

connectionStringAttributes
	| keyValuePairs |
	keyValuePairs := Dictionary
				withAll: ( ( $; split: self connectString ) collect: 
							[ :each |
							| keyValuePair |
							keyValuePair := $= split: each.
							keyValuePair first asUppercase -> keyValuePair second ] ).
	^keyValuePairs!

connectString
	self subclassResponsibility!

createDatabase
	"Private - Override in subclasses"

	^self subclassResponsibility!

dropDatabase
	connection
		ifNotNil: 
			[ connection close.
			connection := nil ]!

execSqlCmd: cmdString stdin: stdinStream
	| process |
	process := ExternalProcess new.
	^
	[ process
		executeCommand: cmdString
		inDirectory: nil
		waitForSeconds: 30
		stdin: stdinStream
		stdout: 
			[ :out |
			( FileStream write: ( FileLocator imageRelative localFileSpecFor: self name , '.stdout.log' ) text: true )
				nextPutAll: out;
				close ]
		stderr: 
			[ :err |
			( FileStream write: ( FileLocator imageRelative localFileSpecFor: self name , '.stderr.log' ) text: true )
				nextPutAll: err;
				close ].
	process processExitCode = 0 ]
			on: ExternalProcessExecuteError
			do: 
				[ :ex |
				ex toTrace.
				false ]!

getOdbcDriver
	^self subclassResponsibility!

isAvailable
	^isAvailable!

isConfigured
	"Private - Answer whether the receiver has the password it needs, and report it if not."

	( self requiresPassword not or: [ self pwd notNil ] ) ifTrue: [ ^true ].
	Notification signal: '<1p> skipped: DOLPHIN_TEST_<2s>_PASSWORD is not set (see Image\TestSettings.example.cmd)'
				<< { self class. self settingsName }.
	^false!

newConnection
	^isAvailable ifTrue: [
		"DBConnection requiredOdbcVersion: self requiredOdbcVersion."
		self basicConnection ]!

odbcDriver
	^odbcDriver ifNil: [ odbcDriver := self getOdbcDriver ]!

prereqsAvailable
	^DBConnection installedOdbcDrivers includes: self odbcDriver!

pwd
	"Private - Answer the password for the test database from the environment, or nil if none is set."

	^self settingNamed: 'PASSWORD'!

requiredOdbcVersion
	^ODBCConstants.SQL_OV_ODBC3!

requiresPassword
	"Private - Answer whether the receiver can only connect with a password from the environment."

	^true!

settingNamed: aString
	"Private - Answer the value of the receiver's environment variable for the setting named by the argument, or nil if it is not set or empty."

	| value |
	value := SessionManager current getenv: 'DOLPHIN_TEST_<1s>_<2s>' << { self settingsName. aString }.
	^( value isNil or: [ value isEmpty ] ) ifFalse: [ value ]!

settingsName
	"Private - Answer the part of the names of the receiver's environment variables that identifies the database system."

	^self subclassResponsibility!

setUp
	( isAvailable := self prereqsAvailable and: [ self isConfigured and: [ self createDatabase ] ] )
		ifTrue: 
			[ Notification signal: '<1p> successfully created test Northwind database. ODBC driver version <2s>'
						<< { self class. self connection driverVersion } ]!

tearDown
	[ self dropDatabase ] on: DBWarning do: [ :ex | 
		"Suppress any log noise"
		ex resume ].
	super tearDown! !

!DBConnectionTestResource categoriesForMethods!
basicConnection!helpers!private! !
canConnect!public!testing! !
connect!helpers!private! !
connection!accessing!private! !
connectionStringAttributes!constants!private! !
connectString!accessing!private! !
createConnection!operations!public! !
createDatabase!operations!private! !
dropDatabase!helpers!private! !
execSqlCmd:stdin:!helpers!private! !
getOdbcDriver!constants!private! !
isAvailable!public!Testing! !
isConfigured!private!testing! !
newConnection!helpers!public! !
odbcDriver!constants!private! !
prereqsAvailable!operations!private! !
pwd!constants!private! !
requiredOdbcVersion!constants!private! !
requiresPassword!private!testing! !
settingNamed:!helpers!private! !
settingsName!constants!private! !
setUp!public!running! !
tearDown!public!running! !
!

!DBConnectionTestResource class methodsFor!

isAvailable
	"We want the DB to be initialized up front when the test suite is being initialized so that the cost is measured there, rather than during the execution of the first test case, but we don't want unavailability of the DB to fail the run, rather we just skip those tests later."

	^super isAvailable or: [ true ]! !

!DBConnectionTestResource class categoriesForMethods!
isAvailable!public!Testing! !
!

