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

SessionManager current bootFinished!

"The image starts the application whose session manager the user's folders define, or else the IDE. Without either,
the boot fails here, and saves no image"
SessionManager current installSessionManager!

SessionManager current defaultResourceLibrary loadFlags: 0!

"The packages have run their initialization as they loaded, so the image mustn't run it again when it starts"
SessionManager initialized: true!

"Mark all the booted packages as base"
Package manager markAllPackagesAsBase!

"Save the booted image"
| devsesh |
SourceManager default flushChanges.
devsesh := SessionManager current.
devsesh onPreSaveImage.
[ devsesh primSnapshot: devsesh imageFileName
	backup: false
	type: 0
	maxObjects: 16384 * 65536	"The VM's limit, ObjectTable::MaxSizeLimit"
] ensure: [ devsesh onPostSaveImage ]!

SessionManager current onExit; primQuit: 0!
