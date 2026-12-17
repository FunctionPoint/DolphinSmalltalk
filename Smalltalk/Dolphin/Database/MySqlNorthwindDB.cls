"Filed out from Dolphin Smalltalk"!

DBConnectionTestResource subclass: #MySqlNorthwindDB
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

MySqlNorthwindDB guid: ( GUID fromString: '{9bfea414-9714-441c-9398-5e8683836e56}' )!

MySqlNorthwindDB comment: ''!

!MySqlNorthwindDB categoriesForClass!Unclassified! !

!MySqlNorthwindDB methodsFor!

clientProgram
	"Answer the path of the MySQL command line client, or nil if none is installed. It may be in the folder of the server or, as newer servers may come without it, in that of another MySQL product such as MySQL Workbench."

	( RegKey localMachineRoot64 lookup: 'SOFTWARE\MySQL AB' )
		ifNotNil: 
			[ :products |
			products subKeys do: 
					[ :each |
					( each valueAt: 'Location' ifAbsent: [ ] )
						ifNotNil: 
							[ :folder |
							#( 'bin\mysql.exe' 'mysql.exe' ) do: 
									[ :name |
									| path |
									path := File composePath: folder subPath: name.
									( File exists: path ) ifTrue: [ ^path ] ] ] ] ].
	^nil!

connectString
	"Notes on options:
		- PAD_SPACE: MySql does not implement CHAR columns correctly. These should be of fixed width, and padded with spaces out to that width. MySql implements them as variable length strings treating the defined length as a maximum (i.e. no differently to varchar). The developers have been claiming since 2006 that this is not a bug because it is documented behaviour, a rather specious argument: https://bugs.mysql.com/bug.php?id=24424. However they have at least included an option that can be passed in the ODBC connection string to request standard SQL behaviour of padding CHAR columns 
		- COLUMN_SIZE_S32: Ensures that long columns return a consisten length. We have to set this explicitly in order to get stable results for the length of long var columns, otherwise we sometimes get a large positive integer value, and sometimes we get -1. I worked out in the end that this depended on whether the ADO tests had been run beforehand, because the driver contains some ~~cretinous~~helpful code that implicitly sets this option if the msado15.dll is found to be loaded in the process when creating a connection. Fortunately the code is open source in github, and I stumbled across this when attempting to understand the padding behaviour."

	^'DRIVER={<1d>};<4s>;UID=<2d>;PWD=<3d>' << { self odbcDriver. self uid. self pwd. self options }!

createDatabase
	| client |
	"N.B. Obviously storing a password in a method and passing it on a command line is insecure, but this is a test database"
	client := self clientProgram.
	client ifNil: 
			[ Notification signal: 'MySQL client program mysql.exe not found'.
			^false ].
	^self execSqlCmd: '"<1s>" -u <2s> -p<3s>'
				<< { client. self uid. self pwd }
		stdin: ( FileStream read: ( ( PackageRelativeFileLocator package: self class owningPackage )
						localFileSpecFor: 'NorthwindMySql.sql' )
				text: true )!

dropDatabase
	self connection ifNotNil: [ :cnxn | cnxn exec: 'DROP DATABASE Northwind' ].
	super dropDatabase!

getOdbcDriver
	| available |
	available := DBConnection installedOdbcDrivers.
	"Use the MariaDB ODBC driver if installed. It still has a lot of quirks, but at least it doesn't change the global CRT state when loaded, or alter its behaviour depending on whether msado15.dll is loaded. It is also still supporting 32-bit in its most recent versions."
	^available detect: [ :each | each beginsWith: 'MariaDB ODBC' ]
		ifNone: 
			[ available detect: [ :each | 'MySQL ODBC * Unicode Driver' match: each ]
				ifNone: [ 'MySQL ODBC 8.0 Unicode Driver' ] ]!

newConnection
	^super newConnection
		ifNotNil: 
			[ :cnxn |
			cnxn
				exec: 'USE northwind';
				exec: 'SET SESSION sql_mode = ''<1s>''' << self sqlMode;
				yourself ]!

options
	"Notes on options:
		- PAD_SPACE: MySql does not implement CHAR columns correctly. These should be of fixed width, and padded with spaces out to that width. MySql implements them as variable length strings treating the defined length as a maximum (i.e. no differently to varchar). The developers have been claiming since 2006 that this is not a bug because it is documented behaviour, a rather specious argument: https://bugs.mysql.com/bug.php?id=24424. However they have at least included an option that can be passed in the ODBC connection string to request standard SQL behaviour of padding CHAR columns 
		- COLUMN_SIZE_S32: Ensures that long columns return a consisten length. We have to set this explicitly in order to get stable results for the length of long var columns, otherwise we sometimes get a large positive integer value, and sometimes we get -1. I worked out in the end that this depended on whether the ADO tests had been run beforehand, because the driver contains some ~~cretinous~~helpful code that implicitly sets this option if the msado15.dll is found to be loaded in the process when creating a connection. Fortunately the code is open source in github, and I stumbled across this when attempting to understand the padding behaviour."

	^self useMariaDbOdbcDriver
		ifTrue: [ 'CHARSET=utf8mb4;OPTION=<d>' << ( 512 | 134217728 )	"(MADB_OPT_FLAG_PAD_SPACE | MADB_OPT_FLAG_COLUMN_SIZE_S32)" ]
		ifFalse: [ 'PAD_SPACE=1;COLUMN_SIZE_S32=1' ]!

prereqsAvailable
	"A MySQL service (of any version) needs to be installed with ODBC driver, and running. Note that it must also be explicitly configured to utf8mb4 character set, or tests that attempt to insert non-BMP characters will error."

	^super prereqsAvailable and: [ self serviceName notNil ]!

serviceName
	"Answer the name of the running MySQL service, e.g. 'MySQL80' or 'MySQL97', or nil if there is none."

	| services |
	services := AdvApiLibrary default.
	^services win32ServiceNames
		detect: [ :each | ( 'MySQL##' match: each ) and: [ services isServiceRunning: each ] ]
		ifNone: [ ]!

settingsName
	^'MYSQL'!

sqlMode
	"Answer the SQL mode the tests need. It is set for each connection, not for the server, as that would affect its other databases too."

	^'PAD_CHAR_TO_FULL_LENGTH,STRICT_TRANS_TABLES,STRICT_ALL_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION'!

uid
	^( self settingNamed: 'USER' ) ifNil: [ 'root' ]!

useMariaDbOdbcDriver
	^self odbcDriver beginsWith: 'MariaDB'! !

!MySqlNorthwindDB categoriesForMethods!
clientProgram!constants!private! !
connectString!constants!private! !
createDatabase!operations!private! !
dropDatabase!operations!private! !
getOdbcDriver!constants!private! !
newConnection!operations!public! !
options!constants!private! !
prereqsAvailable!operations!private! !
serviceName!constants!private! !
settingsName!constants!private! !
sqlMode!constants!private! !
uid!constants!private! !
useMariaDbOdbcDriver!public!testing! !
!

