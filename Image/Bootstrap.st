"The boot of an image that the VM has built from the sources of the base package (BootSessionManager class>>bootstrap:),
which BootSessionManager>>main files in. Every path here is relative to the installation folder, so work from there"
File workingDirectory: FileLocator installRelative basePath!

"The base package holds all the classes and globals that the VM has made. The package manager makes it. Then give them
what the VM leaves to Smalltalk: their categories and protocols"
Package manager.
PackageManager systemPackage setPackageFileName: PackageManager systemPackage fileOutName.
Object owningPackage packageVersion: VMLibrary default versionString.
ProductBuilder new completeBase!

"Load the description of the Dolphin product"
Package manager install: 'Smalltalk\Dolphin\Installation Manager\Dolphin Products.pax'!

"Load the product's packages: those in the folders that the command line names (ProductBuilder class>>folders)"
Notification signal: 'Booting ', DolphinProduct name.
DolphinProduct build!

"Ensure all structures have calculated size to avoid recompilation messages later"
ExternalStructure allSubclasses do: [ :e | e ensureDefined ]!

"Install the session manager of the booted image, which runs when it starts: that of the application that the
user's folders define, or else the IDE's. Without either, the boot fails here. The packages have run their
initialization as they loaded, so the image mustn't run it again when it starts. Mark all the booted packages as
base, and save the image. The boot session is no longer the current one once it has installed the other, so it
handles the errors of the rest itself (BootSessionManager>>failBoot:)"
| boot devsesh |
boot := SessionManager current installSessionManager.
[ SessionManager current defaultResourceLibrary loadFlags: 0.
SessionManager initialized: true.
Package manager markAllPackagesAsBase.
SourceManager default flushChanges.
devsesh := SessionManager current.
devsesh onPreSaveImage.
[ devsesh primSnapshot: devsesh imageFileName
	backup: false
	type: 0
	maxObjects: 16384 * 65536	"The VM's limit, ObjectTable::MaxSizeLimit"
] ensure: [ devsesh onPostSaveImage ] ]
		on: Error, Warning
		do: [ :error | boot failBoot: error ].
boot bootFinished!

SessionManager current onExit; primQuit: 0!
