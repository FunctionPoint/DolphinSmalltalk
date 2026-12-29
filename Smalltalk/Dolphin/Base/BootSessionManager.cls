"Filed out from Dolphin Smalltalk"!

SessionManager subclass: #BootSessionManager
	instanceVariableNames: 'productDetails startTime'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

BootSessionManager guid: ( GUID fromString: '{9dbc5fa6-dace-4809-88b9-83242b7f7d72}' )!

BootSessionManager comment: 'BootSessionManager is the class of the <SessionManager> of an image that the VM has built from the sources of the base package (Dolphin.exe -bootstrap). Its session (#bootstrap:folders:skipTests:) runs the script Image\Bootstrap.st, which boots the product from the folders that the command line names, installs the session manager of the booted image (#installSessionManager), and saves the image. It writes its progress to the standard output. The first error, an unhandled exception or a method that doesn''t compile, ends the boot (#failBoot:): it is reported on the standard output and in the image''s errors file, no image is left, and the exit code is 1.'!

!BootSessionManager categoriesForClass!Development! !

!BootSessionManager methodsFor!

allocConsole
	"Private - Open a console window for this session."

	"Attach to the existing console so that the output goes to the build log"
	( KernelLibrary default attachConsole: ATTACH_PARENT_PROCESS ) ifFalse: [
		KernelLibrary default allocConsole ]
!

basicTertiaryStartup
	"Perform tertiary system startup operations."

	"Nothing to do - this SessionManager should never be installed on startup anyway?"!

bootFinished
	| endTime duration |
	endTime := DateAndTime now.
	duration := endTime - startTime.
	self stdout nextPutAll: 'Boot completed at'; print: endTime; nextPutAll: ', duration '.
	duration printHumanReadableOn: self stdout.
	self stdout cr; flush
	
!

bootStarted
	startTime := DateAndTime now.
	self stdout nextPutAll: 'Boot started at'; print: startTime; cr
!

deleteSourceFiles
	"Private - Delete any source files with names derived from the current image path."

	#( 'sml' 'chg' ) do: 
			[ :each |
			| path |
			path := File path: self imagePath extension: each.
			( File exists: path ) ifTrue: [ File delete: path ] ]!

failBoot: anException
	"Private - End the boot at its first error, anException: an unhandled exception, or the
	notification of a method that doesn't compile (#onUnhandledNotification:). Report it on the
	standard output and in the image's errors file, delete the image that the boot may have
	saved, or that an earlier boot left, with its source files, and quit with the exit code 1.
	Each part is guarded, as an unhandled error here would come back to this method."

	| text |
	text := 
			[ | stream |
			stream := String writeStream.
			stream nextPutAll: 'Boot failed: '.
			( anException isKindOf: CompilerErrorNotification )
				ifTrue: 
					[ stream
						display: anException methodClass;
						nextPutAll: '>>';
						display: anException selector;
						nextPutAll: ' doesn''t compile, line ';
						print: anException line;
						nextPutAll: ': ';
						nextPutAll: anException errorMessage ]
				ifFalse: 
					[ stream
						nextPutAll: anException description;
						cr;
						cr.
					anException printTraceOn: stream depth: 40 ].
			stream contents trimBlanks ]
					on: Error
					do: [ :error | 'Boot failed: ' , anException class name ].
	"The standard output ends each line as it writes it"
	[ text lines do: 
			[ :each |
			self stdout
				nextPutAll: each;
				cr ].
	self stdout flush ] on: Error do: [ :error | ].
	[ | log |
	log := FileStream
				write: ( File path: self imagePath extension: 'errors' )
				mode: #append
				check: false
				type: #binary.
	[ log nextPutAll: ( text , String lineDelimiter ) asByteArray ] ensure: [ log close ] ] on: Error do: [ :error | ].
	[ self class sourceManager closeSources.
	( File exists: self imageFileName ) ifTrue: [ File delete: self imageFileName ].
	self deleteSourceFiles ] on: Error do: [ :error | ].
	self primQuit: 1!

installSessionManager
	"Install the session manager of the booted image, which runs when the image
	starts: that of the user's application (#sessionManagerClass). Without one,
	the boot fails. Answer the boot session, which handles the errors of the rest
	of the boot. That is no longer the receiver: the installation swaps the
	identities of the old and the new session manager (SessionManager
	class>>current:), so the receiver is now the new one, and the boot session is
	the object that was made for it."

	| new |
	new := self sessionManagerClass asSessionManagerClass basicNew.
	new install.
	^new!

keepAlive
	"We stay alive until explicitly terminated."

	^self!

logError: anException
	"Append details about the unhandled exception, anException, to the session error log.
	Ignored for runtime systems, but it is suggested that subclasses perform some appropriate
	form of error logging. The VM crash dump is one such facility (it doesn't cause a crash and
	can be used for generating a VM walkback to the crash dump file at any time)"

	"Write to the crash dump log - this always works"

	VMLibrary default
		dump: anException description
		path: nil
		stackDepth: -1
		walkbackDepth: -1.
	
	[ | target |
	target := self stderr.
	target
		next: 40 put: $-;
		nextPutAll: 'Unhandled exception - '.
	anException printTraceOn: target.
	target
		next: 40 put: $-;
		cr;
		cr;
		flush ]
			on: Error
			do: [ :e | ]!

main
	self bootStarted.

	self stdout nextPutAll: 'Loading boot script...'; cr; flush.

	self class sourceManager fileIn: ( FileLocator installRelative localFileSpecFor: 'Image\Bootstrap.st' )!

onPreSaveImage
	"Private - Perform pre-image save actions (but without the MemoryManager>>onPreSaveImage,
	since this causes a problem when saving an image. This method should be removed later to
	re-inherit the superclass version."

	self trigger: #imageSaveStarting.
	self saveSessionState.
	
	"MemoryManager current onPreSaveImage."
	self class environment at: #Delay ifPresent: [ :d | d onPreSaveImage ]
!

onUnhandledNotification: aNotification
	"The unhandled Notification, aNotification, occurred in the active Process. A method that
	doesn't compile ends the boot; other notifications are progress, written to the standard output."

	( aNotification isKindOf: CompilerErrorNotification ) ifTrue: [ ^self failBoot: aNotification ].
	^super onUnhandledNotification: aNotification!

openConsole
	self
		allocConsole;
		openConsoleStreams!

openSources
	"Private - Open the source files with names derived from the current image path.
	An image that the VM has built from the sources (#bootstrap:folders:skipTests:) has none until
	the boot compresses the sources (SourceManager>>compressSources): the methods
	and comments keep their source as Strings. So delete any that a previous boot
	left there."

	self deleteSourceFiles.
	self class sourceManager openSources: self imagePath.
	self stdout
		nextPutAll: 'Dolphin Smalltalk Boot';
		cr.
	VMLibrary default versionInfo legalCopyrights do: 
			[ :each |
			self stdout
				nextPutAll: each;
				cr ].
	self stdout flush!

primaryStartup
	"Private - Perform very early startup actions.
	We must initialize the source manager fairly early on so that we can use the change log."

	self basicPrimaryStartup.
	self openSources!

productDetails
	"Private - Answers an eight element<Array> describing this version of the development environment

	1. <readableString> Product name 
	2. <readableString> Short product name
	3. <Float> Version number
	4. <readableString> Version special
	5. <Integer> Image patch level
	6 <readableString> Very short product name
	7 <readableString> Serial number
	8 <readableString> Boot source info"

	productDetails isNil ifTrue: [ productDetails := VMLibrary default defaultProductDetails ].
	^productDetails!

productDetails: anArray
	"Private - Sets the receiver's product details to an eight element<Array> 
	describing this version of the development environment"

	productDetails := anArray!

productVersion
	"Answers the <Float> version of this product"
	
	^VMLibrary default defaultProductDetails at: 3
!

quit: anInteger
	"Private - Force a close down of the session with the specified exit code."

	self onExit == true ifTrue: [ self primQuit: anInteger ].
	^false	"cancelled"!

saveImageDefault
	"Save an image of the current session to the default persistant store (whatever that is)."

	self class sourceManager flushChanges.
	self snapshot.!

sessionManagerClass
	"Private - Answer the class of the session manager of the booted image. That is
	the application's if the packages in the user's folders of the product
	(ProductBuilder class>>userFolders) define one: a runtime session manager,
	such as a subclass of RuntimeSessionManager or ConsoleSessionManager, that
	has no subclasses. Its #main starts the application. Without one, it is the
	development system's. Signal an error if the user's folders define more than
	one, or if there is neither an application nor the IDE."

	| candidates |
	candidates := SessionManager allSubclasses select: 
					[ :each |
					each isRuntime and: 
							[ each subclasses isEmpty
								and: [ each owningPackage notNil and: [ ProductBuilder isUserPackage: each owningPackage ] ] ] ].
	candidates size = 1 ifTrue: [ ^candidates first ].
	candidates isEmpty
		ifFalse: 
			[ ^self error: 'The product holds the session managers of more than one application: '
						, ( ( candidates collect: [ :each | each name ] ) asSortedCollection: [ :a :b | a <= b ] ) asArray
								displayString ].
	^Smalltalk at: #DevelopmentSessionManager
		ifAbsent: 
			[ self error: 'The product holds neither the session manager of an application nor the IDE (Smalltalk\IDE)' ]!

shellClosed: aShell
	"Inform the receiver that aShell has been closed"
!

shellOpened: aShell
	"Inform the receiver that aShell has been opened"


!

shutdown
	"Perform shutdown operations before the VM puts out the lights. Note that if the boot
	session is successful, this will never be reached since the BootSessionManager will have
	been replaced with the session manager of the booted image before it exits (#installSessionManager)."

	[ self traceLine: 'Shutting down boot session' ] on: Error do: [ :ex | ].
	super shutdown!

snapshot
	"Private - Performs a snapshot of the current image."
	
	Notification signal: 'Saving booted image to ', self imageFileName.
	self snapshot: self imageFileName!

startUI
	"Start up the input loop/message loop (instruct InputState appropriate depending on whether
	this is a GUI or console session)."

	self inputState consoleStartup!

traceStream
	"Answer a <puttableStream> onto the session's trace output device."

	^stdioStreams isNil ifTrue: [ super traceStream ] ifFalse: [ self stdout ]!

unhandledException: anException
	"Private - The unhandled Exception, anException, occurred in the active Process: an error or
	a warning. It ends the boot, whether or not it is resumable."

	^self failBoot: anException! !

!BootSessionManager categoriesForMethods!
allocConsole!operations!private! !
basicTertiaryStartup!operations-startup!public! !
bootFinished!event handling!public! !
bootStarted!event handling!public! !
deleteSourceFiles!operations-source files!private! !
failBoot:!exceptions!private! !
installSessionManager!operations-startup!public! !
keepAlive!idling!public! !
logError:!operations-logging!public! !
main!operations-startup!public! !
onPreSaveImage!event handling!public! !
onUnhandledNotification:!event handling!public! !
openConsole!operations!public! !
openSources!operations-source files!private! !
primaryStartup!operations-startup!private! !
productDetails!accessing!private!product! !
productDetails:!accessing!private!product! !
productVersion!accessing!product!public! !
quit:!operations-shutdown!private! !
saveImageDefault!operations-saving!public! !
sessionManagerClass!helpers!private! !
shellClosed:!operations-startup!private! !
shellOpened:!operations-startup!private! !
shutdown!operations-shutdown!public! !
snapshot!operations-saving!private! !
startUI!operations-startup!public! !
traceStream!accessing!operations-logging!public! !
unhandledException:!exceptions!private! !
!

!BootSessionManager class methodsFor!

bootPackages: aCollection
	"Run the initialization of each <Package> in aCollection, in order: the
	class-side #initialize methods of its classes, then its #boot."

	aCollection do: [ :each | each initializeAndBoot ]!

bootstrap: aString folders: anArray skipTests: aBoolean
	"Start the first session of an image that the VM has built from the
	sources of the base package, as the VM starts that of a saved image. Its
	main process runs the script Image\Bootstrap.st, which boots the product
	and saves it as the image at the path aString. The product is the packages
	in the folders whose paths anArray holds, and in their subfolders, but none
	in a folder called Tests if aBoolean is true."

	ProductBuilder folders: anArray skipTests: aBoolean.
	self initialized: false.
	self current onStartup: { aString. 0 }!

imageExtension
	"Answer the suffix for an executable image file"

	^'img'.!

productPackagePaths
	"Answer an <OrderedCollection> of the paths of the packages of the product,
	relative to the installation folder, in the order in which they are loaded
	and initialized. The product holds every package in its folders and their
	subfolders (ProductBuilder class>>folders): the base package first, then
	the package files sorted by path, but each after its prerequisites."

	^ProductBuilder new packagePaths!

productPackages
	"Answer an <OrderedCollection> of the installed packages of the product, in
	the order in which they are loaded and initialized."

	^self productPackagePaths collect: [ :each | Package manager packageNamed: ( File splitStemFrom: each ) ]! !

!BootSessionManager class categoriesForMethods!
bootPackages:!initializing!public! !
bootstrap:folders:skipTests:!operations-startup!public! !
imageExtension!constants!public! !
productPackagePaths!accessing!public! !
productPackages!accessing!public! !
!

