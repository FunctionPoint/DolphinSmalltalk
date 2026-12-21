"This script is in Image\, next to the boot image, because the boot image files in Boot.st from the current folder.
Every other path here is relative to the root folder (the parent of Image\), so work from there"
File workingDirectory: SessionManager current imageBase , '..'!

"Apply any patches not yet consolidated into the boot image that are required to load the system package"
SourceManager default fileIn: 'Image\PreBoot.st'!

"Reload the base package constituents to reflect any changes since the boot image was created."
SourceManager default fileIn: 'Smalltalk\Dolphin\Base\BootSessionManager.cls'!
SessionManager current updateBootImage!

"The system package isn't reloaded from a package file, so give its file name the right extension here"
PackageManager systemPackage setPackageFileName: PackageManager systemPackage fileOutName!

"When asked to update the boot image itself (UpdateBootImage.cmd), save what has been done so far as the
new boot image instead of booting the product. Forget the installation folder first, so that the boot
image works it out again wherever it is started"
( SessionManager current argv at: 3 ifAbsent: [ nil ] ) = 'UpdateBoot'
	ifTrue:
		[ BootSessionManager classPool at: 'InstallationDirectory' put: nil.
		SourceManager default fileIn: 'Smalltalk\Dolphin\Base\Boot\Boot.st' ]!

"Install some bare bones packages to get the Installation Management system working"
Package manager install: 'Smalltalk\Dolphin\Registry\Dolphin Registry Access.pax'!

"We need this to install any packages containing binaries"
Package manager install: 'Smalltalk\Dolphin\System\Base64\Dolphin Base64.pax'!

"Set Dolphin package version and about operation"
Object owningPackage
	packageVersion: VMLibrary default versionString!

"Load the description of the Dolphin product"
Package manager install: 'Smalltalk\Dolphin\Installation Manager\Dolphin Products.pax'!

"Save the product image next to the boot image (in Image\), not in the current folder, and load the product's packages into it"
SessionManager current saveImage: ( File fullPathOf: 'Dolphin' relativeTo: SessionManager current imageBase ).
Notification signal: 'Booting ', DolphinProduct name.
DolphinProduct boot!

"Ensure all structures have calculated size to avoid recompilation messages later"
ExternalStructure allSubclasses do: [ :e | e ensureDefined ]!

SessionManager current bootFinished!

DevelopmentSessionManager installNew!

SessionManager current defaultResourceLibrary loadFlags: 0.
SessionManager current stashBootInfo!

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

"Remove unnecessary .chg files (the boot image's, which is next to the booted image in Image\)"
| bootChanges |
bootChanges := File fullPathOf: 'DBOOT.chg' relativeTo: SessionManager current imageBase.
( File exists: bootChanges ) ifTrue: [ File delete: bootChanges ]!

SessionManager current onExit; primQuit: 0!


