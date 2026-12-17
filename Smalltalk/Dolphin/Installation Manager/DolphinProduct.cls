"Filed out from Dolphin Smalltalk"!

Object subclass: #DolphinProduct
	instanceVariableNames: 'versionMask'
	classVariableNames: 'Current'
	poolDictionaries: ''
	classInstanceVariableNames: ''!

DolphinProduct guid: ( GUID fromString: '{0bcc007b-10ed-40ce-940e-83882e2f70d8}' )!

DolphinProduct comment: 'DolphinProduct describes the Dolphin Smalltalk product: its name and version, and the packages that it contains. The boot script (Image\Boot.st) uses it to load those packages into the product image.'!

!DolphinProduct categoriesForClass!System-Support! !

!DolphinProduct methodsFor!

allPackages
	"Answer an <OrderedCollection> of Packages associated with the receiver. This includes
	all of the prerequisite packages that are required by the named packages
	of the receiver"

	| set |
	set := IdentitySet new.
	self packages do: [ :each | each addAllPrerequisitesTo: set ].
	^set asOrderedCollection.!

basicLoad
	"Private - Loads the required packages into the image for the receiver. 
	Does not remove any packages that should not be present"

	"Inform the development system of it's new product state"

	| packageManager |
	self installProductDetails.
	packageManager := Package manager.
	self contents do: 
			[ :each | 
			| name |
			name := File splitStemFrom: each.
			packageManager packageNamed: name
				ifNone: 
					[ [ packageManager install: each ] on: packageManager prerequisiteNotFoundSignal
						do: [ :ex | ex resume: ( File splitPathFrom: each ) ] ] ].
	Smalltalk developmentSystem beNotChanged!

beCurrent
	"Sets the singleton instance which represents the current product of this image
	to the receiver"

	Current := self!

boot
	self loadShrinkAndCompress.
	self installSystemFolderOptions

!

calcSystemFolderExtentFor: aPoint 
	"Answer a system folder extent that will yield the specified extent for the folder list
	view. Makes a reasonable attempt to be independent of the OS and theme (should work on XP
	and Vista)."

	| toolbarHeight metrics systemMetricsClass |

	systemMetricsClass := Smalltalk at:  #SystemMetrics ifAbsent: [
		^aPoint + ( 20 @ 85 ) ].

	metrics := systemMetricsClass current.
	toolbarHeight := 26.
	^aPoint + ( 0 @ ( toolbarHeight + metrics menuBarHeight + metrics nonClientMetrics iCaptionHeight ) ) 
		+ ( metrics sizingFrameExtent * 2 )!

contents
	"Answer an <OrderedCollection> of the paths of the packages in the product image, relative to the
	installation folder, in the order in which they are loaded."

	| answer |
	answer := OrderedCollection new.
	"Some loaded by boot part 2 script"
	answer
		add: 'Smalltalk\Dolphin\Base\Dolphin.pax';
		add: 'Smalltalk\Dolphin\Base\Dolphin Message Box.pax';
		add: 'Smalltalk\Dolphin\Base\Dolphin Source Fileout.pax';
		add: 'Smalltalk\Dolphin\Base\Dolphin Anonymous Classes.pax';
		add: 'Smalltalk\Dolphin\Base\Dolphin Command-line Parser.pax';
		add: 'Smalltalk\Dolphin\Base\Dolphin SizeIs Fields.pax';
		add: 'Smalltalk\Dolphin\Base\Dolphin Conformant Array Fields.pax';
		add: 'Smalltalk\Dolphin\System\Filer\Dolphin Literal Filer.pax';
		add: 'Smalltalk\Dolphin\Registry\Dolphin Registry Access.pax';
		add: 'Smalltalk\Dolphin\System\Base64\Dolphin Base64.pax';
		add: 'Smalltalk\Dolphin\System\Compiler\Smalltalk Parser.pax';
		add: 'Smalltalk\Dolphin\System\Compiler\Smalltalk Compiler.pax';
		add: 'Smalltalk\Dolphin\System\Recent\Dolphin Recent Menu.pax';
		add: 'Smalltalk\Dolphin\MVP\Models\Value\Dolphin Value Models.pax';
		add: 'Smalltalk\Dolphin\MVP\Type Converters\Dolphin Type Converters.pax';
		add: 'Smalltalk\Dolphin\System\Random\Dolphin Random Stream.pax';
		add: 'Smalltalk\Dolphin\MVP\Base\Dolphin Basic Geometry.pax';
		add: 'Smalltalk\Dolphin\MVP\Base\Dolphin MVP Base.pax';
		add: 'Smalltalk\Dolphin\MVP\Dialogs\Common\Dolphin Common Dialogs.pax';
		add: 'Smalltalk\Dolphin\MVP\Dialogs\Common\Dolphin Common Print Dialog.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Text\Dolphin Text Presenter.pax';
		add: 'Smalltalk\Dolphin\Base\Dolphin Additional Sort Algorithms.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\List\Dolphin List Presenter.pax';
		add: 'Smalltalk\Dolphin\MVP\Models\List\Dolphin List Models.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Choice\Dolphin Choice Presenter.pax';
		add: 'Smalltalk\Dolphin\MVP\Views\Scrollbars\Dolphin Scrollbars.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Number\Dolphin Number Presenter.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Shell\Dolphin Document Presenter.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Shell\Dolphin Legacy Document Presenter.pax';
		yourself.
	answer
		add: 'Smalltalk\Dolphin\MVP\Models\Tree\Dolphin Tree Models.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Tree\Dolphin Tree Presenter.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Boolean\Dolphin Boolean Presenter.pax';
		add: 'Smalltalk\Dolphin\MVP\Views\Common Controls\Dolphin Common Controls.pax';
		add: 'Smalltalk\Dolphin\MVP\Views\Control Bars\Dolphin Control Bars.pax';
		add: 'Smalltalk\Dolphin\MVP\Views\Styled Views\Dolphin Styled Views.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Collection\Dolphin Collection Presenters.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Folder\Dolphin Folder Presenter.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Tree\Dolphin Tree List Presenter.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Accelerator\Dolphin Accelerator Presenter.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Font\Dolphin Font Presenter.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Image\Dolphin Image Presenter.pax';
		add: 'Smalltalk\Dolphin\MVP\Views\MoenTree\Dolphin MoenTree View.pax';
		yourself.
	"These views have to be loaded before the development system because they have #publishedAspects, etc, methods"
	answer
		add: 'Smalltalk\Dolphin\Base\Dolphin Legacy Date & Time.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Date Time\Dolphin Date Time Presenters.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Radio\Dolphin Radio Buttons.pax';
		add: 'Smalltalk\Dolphin\MVP\Views\Date Time\Dolphin Date Time Controls.pax';
		add: 'Smalltalk\Dolphin\MVP\Views\Slider\Dolphin Slider Control.pax';
		add: 'Smalltalk\Dolphin\MVP\Views\SpinButton\Dolphin SpinButton Control.pax';
		add: 'Smalltalk\Dolphin\MVP\Views\Tooltips\Dolphin Tooltips.pax';
		add: 'Smalltalk\Dolphin\MVP\Views\Cards\Dolphin Card Containers.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Color\Dolphin Color Presenter.pax';
		add: 'Smalltalk\Dolphin\MVP\Views\Scintilla\Dolphin Scintilla View.pax';
		add: 'Smalltalk\Dolphin\MVP\Dialogs\Find\Dolphin Find Dialog.pax';
		add: 'Smalltalk\Dolphin\MVP\Views\Sliding Tray\Dolphin Slidey-Inney-Outey Thing.pax';
		yourself.

	"Load up the Transcript - still dependent upon RichTextEdit at present"
	answer
		add: 'Smalltalk\Dolphin\MVP\Dialogs\Progress\Dolphin Progress Dialog.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Text\Dolphin Rich Text Presenter.pax';
		add: 'Smalltalk\Dolphin\IDE\Base\Dolphin Transcript.pax';
		yourself.

	"The development system itself"
	answer
		add: 'Smalltalk\Dolphin\System\Trace\Debug Trace Stream.pax';
		add: 'Smalltalk\Contributions\Refactory\Refactoring Browser\Parser\RBParser.pax';
		add: 'Smalltalk\Contributions\Refactory\Refactoring Browser\Environments\RBEnvironments.pax';
		add: 'Smalltalk\Contributions\Refactory\Refactoring Browser\Change Objects\RBChangeObjects.pax';
		add: 'Smalltalk\Dolphin\IDE\Base\Development System.pax';
		yourself.

	"Hmmm, try and break dependency of Installation Manager on the development system"
	answer
		add: 'Smalltalk\Dolphin\Installation Manager\Dolphin Products.pax';
		yourself.

	"Base"
	answer
		add: 'Smalltalk\Dolphin\MVP\Views\SysLink\Dolphin SysLink Control.pax';
		add: 'Smalltalk\Contributions\Refactory\Refactoring Browser\Formatters\RBFormatters.pax';
		add: 'Smalltalk\Dolphin\System\Announcements\Dolphin Announcements.pax';
		addAll: #( 'Smalltalk\Dolphin\MVP\Presenters\Prompters\Dolphin Choice Prompter.pax' 'Smalltalk\Dolphin\MVP\Presenters\Prompters\Dolphin In-place Text Editor.pax' 'Smalltalk\Dolphin\MVP\Presenters\Prompters\Dolphin Integer Prompter.pax' 'Smalltalk\Dolphin\MVP\Presenters\Prompters\Dolphin Key-Value Prompter.pax' 'Smalltalk\Dolphin\MVP\Presenters\Prompters\Dolphin Prompter.pax' );

		add: 'Smalltalk\Dolphin\ActiveX\COM\OLE COM.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Structured Storage\OLE Structured Storage.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Shell\Windows Shell.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Automation\ActiveX Automation.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Components\Font\OLE Font.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\ListTree\Dolphin List Tree Presenter.pax';
		yourself.

	"Active-X control hosting and support packages"
	answer
		add: 'Smalltalk\Dolphin\ActiveX\Persist\OLE Persistence Base.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Persist\OLE Persistence and Data Transfer.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Connection Points\ActiveX Connection Points.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Categories\ActiveX Categories.pax';
		add: 'Smalltalk\Dolphin\ActiveX\OCX\ActiveX Control Hosting.pax';
		yourself.

	"GDI+"
	answer
		add: 'Smalltalk\Dolphin\MVP\Gdiplus\Gdiplus.pax';
		add: 'Smalltalk\Dolphin\MVP\Gdiplus\Gdiplus ImageView.pax';
		yourself.

	"Base System Icons"
	answer
		add: 'Smalltalk\Dolphin\MVP\Icons\Dolphin Text Tile Icons.pax';
		add: 'Smalltalk\Dolphin\MVP\Icons\Dolphin Base Icons.pax';
		yourself.

	"Additional development tools"
	answer
		add: 'Smalltalk\Dolphin\IDE\Tools\ActiveX Automation Development.pax';
		yourself.

	"Deprecated pieces"
	answer
		add: 'Smalltalk\Dolphin\MVP\Views\Scintilla\Dolphin Scintilla View (Deprecated).pax';
		yourself.

	"Add-ons"
	answer
		add: 'Smalltalk\Dolphin\Sockets\Dolphin Sockets.pax';
		add: 'Smalltalk\Dolphin\Sockets\Sockets Connection.pax';
		add: 'Smalltalk\Dolphin\Sockets\WinInet.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Components\ADO\ADODB.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Components\CDO\CDO.pax';
		yourself.

	"Burning River"
	answer
		add: 'Smalltalk\Contributions\Burning River\KernelLibraryExtensions\KernelLibraryExtensions.pax';
		add: 'Smalltalk\Contributions\Burning River\InheritableFile\InheritableFile.pax';
		add: 'Smalltalk\Contributions\Burning River\ExternalProcess\ExternalProcess.pax'.

	"Udo Schneider"
	answer add: 'Smalltalk\Contributions\Udo Schneider\US ExternalProcess Extensions.pax'.

	"Active-X components"
	answer
		add: 'Smalltalk\Dolphin\ActiveX\Components\XML DOM\XML DOM.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Components\XML DOM\XML DOM Visitor.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Components\Scripting\ActiveX Scripting.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Components\VBScript\VBScript Regular Expressions.pax'.

	"Camp Smalltalk SUnit"
	answer
		add: 'Smalltalk\Contributions\Camp Smalltalk\SUnit\SUnitPreload.pax';
		add: 'Smalltalk\Contributions\Camp Smalltalk\SUnit\SUnit.pax';
		add: 'Smalltalk\Contributions\Camp Smalltalk\SUnit\SUnitUI.pax';
		yourself.

	"GDI+"
	answer
		add: 'Smalltalk\Dolphin\MVP\Gdiplus\Samples\Gdiplus ImageView Sample.pax';
		yourself.

	"Add-ons"
	answer
		add: 'Smalltalk\Dolphin\ActiveX\Shell\Windows Shell Namespace.pax';
		add: 'Smalltalk\Dolphin\IDE\Tools\Dolphin IDE Tools.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Components\WebView2\WebView2.pax';
		yourself.

	"Now the samples"
	answer
		add: 'Smalltalk\Samples\MVP\Animal Game\Animals.pax';
		add: 'Smalltalk\Samples\MVP\RegEdit\RegEdit.pax';
		add: 'Smalltalk\Samples\MVP\Playground\Playground.pax';
		add: 'Smalltalk\Samples\MVP\Scribble\Scribble.pax';
		add: 'Smalltalk\Samples\MVP\Etch-a-Sketch\Etch-a-Sketch.pax';
		add: 'Smalltalk\Samples\MVP\Notepad\Notepad.pax';
		add: 'Smalltalk\Samples\MVP\Hello World\Hello World.pax';
		add: 'Smalltalk\Samples\MVP\Better Hello World\Better Hello World.pax';
		add: 'Smalltalk\Samples\ActiveX\EnumRECT\EnumRECT.pax';
		add: 'Smalltalk\Samples\ActiveX\Web Browser\Simple Web Browser.pax';
		add: 'Smalltalk\Samples\MVP\Calculator\Calculator.pax';
		add: 'Smalltalk\Samples\MVP\Personal Money\PersonalMoney.pax';
		add: 'Smalltalk\Samples\MVP\Video Library\Video Library.pax';
		add: 'Smalltalk\Samples\MVP\Bouncing Balls\Bouncing Balls.pax';
		add: 'Smalltalk\Samples\MVP\Sliding Ball Demo\SlidingBallDemo.pax';
		add: 'Smalltalk\Samples\IDE\Dolphin IDE Extension Example.pax';
		add: 'Smalltalk\Samples\MVP\Wordpad\Wordpad.pax';
		add: 'Smalltalk\Samples\Database\DumpTable\DumpTable.pax';
		yourself.

	"Differences Presenter"
	answer
		add: 'Smalltalk\Dolphin\MVP\Presenters\Difference\Diff Algorithm.pax';
		add: 'Smalltalk\Dolphin\MVP\Presenters\Difference\Dolphin Differences Presenter.pax';
		yourself.

	"OA SUnit extensions"
	answer add: 'Smalltalk\Contributions\Camp Smalltalk\SUnit\OA SUnit Extensions.pax'.

	"Metaprog contributions"
	answer add: 'Smalltalk\Contributions\MetaProg\Abbreviations\MetaProg Abbreviations.pax'.

	"Jeff Odell's SUnit browser"
	answer
		add: 'Smalltalk\Contributions\Odellsoft\SUnitBrowser\SUnitBrowserModelApp.pax';
		add: 'Smalltalk\Contributions\Odellsoft\SUnitBrowser\SUnitBrowser.pax';
		yourself.

	"Add-ons"
	answer
		add: 'Smalltalk\Dolphin\System\Win32\Windows Service Manager.pax';
		add: 'Smalltalk\Dolphin\Database\Database Connection Base.pax';
		add: 'Smalltalk\Dolphin\Database\Database Connection.pax';
		add: 'Smalltalk\Dolphin\Database\Database Connection (Deprecated).pax';
		add: 'Smalltalk\Dolphin\System\Continuations\Dolphin Continuations.pax';
		add: 'Smalltalk\Contributions\Refactory\Refactoring Browser\Refactorings\RBReferenceFinder.pax';
		yourself.

	"More Samples"
	answer
		add: 'Smalltalk\Samples\Sockets\Chat\Chat.pax'.

	"XmlPad Sample"
	answer
		add: 'Smalltalk\Dolphin\Registry\Dolphin Registry Serialisation.pax';
		add: 'Smalltalk\Samples\MVP\XmlPad\XmlPad.pax';
		yourself.

	"Ian's bits"
	answer
		add: 'Smalltalk\Contributions\IDB\IDB Method History.pax';
		add: 'Smalltalk\Contributions\IDB\IDB Common.pax';
		add: 'Smalltalk\Contributions\IDB\IDB Chunk Browser.pax';
		add: 'Smalltalk\Contributions\IDB\IDB Profiler.pax';
		add: 'Smalltalk\Contributions\IDB\IDB File Browser.pax';
		add: 'Smalltalk\Contributions\IDB\IDB DeviceIndependentBitmap.pax';
		add: 'Smalltalk\Contributions\IDB\IDB Image Library.pax';
		add: 'Smalltalk\Contributions\IDB\IDB MultipleFileOpenDialog.pax';
		add: 'Smalltalk\Contributions\IDB\IDB IDE Package Backup.pax';
		yourself.

	"Solutions Software components"
	answer
		add: 'Smalltalk\Contributions\Solutions Software\SSW ListView Extensions.pax';
		add: 'Smalltalk\Contributions\Solutions Software\SSW Widget Enhancements.pax';
		add: 'Smalltalk\Contributions\Solutions Software\SSW EditableListView.pax';
		add: 'Smalltalk\Contributions\Solutions Software\SSW Widget Development.pax';
		add: 'Smalltalk\Contributions\Solutions Software\SSW EditableListView Demo.pax';
		yourself.
		
	"STON"
	answer
		add: 'Smalltalk\Contributions\svenc\STON\STON-Core.pax';
		add: 'Smalltalk\Contributions\svenc\STON\STON-Text support.pax';
		add: 'Smalltalk\Dolphin\System\STON\Dolphin STON.pax';
		add: 'Smalltalk\Dolphin\System\STON\Dolphin STON-Core.pax';
		add: 'Smalltalk\Dolphin\System\STON\Dolphin STON-MVP.pax';
		add: 'Smalltalk\Dolphin\System\STON\Dolphin STON-Legacy Date & Time.pax';
		yourself.

	"ITC Gorisek"
	answer
		add: 'Smalltalk\Contributions\ITC Gorisek\Yaxo\YAXO Base.pax';
		add: 'Smalltalk\Contributions\ITC Gorisek\Yaxo\YAXO DOM.pax';
		yourself.

	"Add-ons"
	answer
		add: 'Smalltalk\Dolphin\Lagoon\Lagoon Image Stripper.pax';
		add: 'Smalltalk\Dolphin\Lagoon\Application Deployment Kit.pax';
		add: 'Smalltalk\Dolphin\System\Win32\Dolphin File System Watcher.pax';
		add: 'Smalltalk\Dolphin\System\Win32\Dolphin Memory-Mapped Files.pax';
		add: 'Smalltalk\Dolphin\System\Win32\Dolphin Overlapped IO.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Components\WinHttp\WinHttp.pax';
		add: 'Smalltalk\Dolphin\System\Win32\Windows HTTP Server.pax';
		add: 'Smalltalk\Dolphin\System\Win32\Windows Data Protection API.pax';
		add: 'Smalltalk\Dolphin\System\Win32\Windows Ini Files.pax';
		add: 'Smalltalk\Dolphin\ActiveX\Property Bags\ActiveX Property Bags.pax';
		addAll: #( 'Smalltalk\Dolphin\MVP\Metafiles\Dolphin Metafile Records.pax' 'Smalltalk\Dolphin\MVP\Metafiles\Dolphin Metafiles.pax' );
		add: 'Smalltalk\Dolphin\Utilities\Tutorials\Tutorial Player.pax';
		add: 'Smalltalk\Dolphin\Utilities\Tutorials\Learn Smalltalk.pax';
		add: 'Smalltalk\Dolphin\Utilities\IPHelp\IP Help API.pax';
		yourself.

	"Samples"
	answer
		add: 'Smalltalk\Samples\ActiveX\Random\COM Random Stream.pax';
		add: 'Smalltalk\Samples\Console\Hello World\Hello World (Console).pax';
		add: 'Smalltalk\Samples\Console\Catenate\Catenate.pax';
		add: 'Smalltalk\Samples\Console\Calculator\Calculator (Console).pax';
		add: 'Smalltalk\Samples\Utilities\File System Monitor.pax';
		add: 'Smalltalk\Samples\Lagoon\Autoplay\Autoplay.pax';
		add: 'Smalltalk\Samples\MVP\Generative Music\Midi.pax';
		add: 'Smalltalk\Samples\MVP\Generative Music\Plimbole.pax'.
	"add: 'Smalltalk\Samples\Code Mentor Partner\Code Mentor Partner.pax';"

	"Refactoring Browser (third party) - First load dummy RBParser package which aliases all the RB parser classes to Smalltalk Parser"
	answer
		add: 'Smalltalk\Contributions\Refactory\Refactoring Browser\Refactorings\RBRefactorings.pax';
		add: 'Smalltalk\Contributions\Refactory\Refactoring Browser\SmallLint\RBSmallLint.pax'.

	"Camp Smalltalk Custom refactorings"
	answer
		add: 'Smalltalk\Contributions\Camp Smalltalk\Refactoring Browser\Refactorings\CSRefactorings.pax'.

	"Dolphin native Refactoring Browser integration"
	answer
		add: 'Smalltalk\Dolphin\IDE\Tools\Dolphin Refactoring Browser.pax'.

	^answer!

defaultSystemFolderColor
	"Private - Reference Color indirectly to eliminate hard dependency on Dolphin MVP Base.
	This method will only be called if SmalltalkSystemShell is loaded, in which case Color will be as well."

	^( Smalltalk at: #Color )
		r: 41
		g: 124
		b: 182.!

defaultSystemFolderExtent
	^865 @ 370!

displayOn: aStream
	"Append a textual representation of the receiver to the <puttableStream> argument
	as a user might want to see it."

	aStream
		display: self fullName;
		space;
		display: self version!

foldLiterals
	Class foldLiteralStrings!

fullName
	"Answer the full product name associated with the receiver"

	^'Dolphin Smalltalk'!

installProductDetails
	"Private - Informs the development system of the details of the receiver" 

	SessionManager current productDetails: self productDetails
!

installProductSounds
	"Private - Installs the sounds scheme for the receiver" 

	Sound clearRegistry.!

installSystemFolderOptions
	Smalltalk at: #SmalltalkSystemShell
		ifPresent: [ :systemFolder | self installSystemFolderOptions: systemFolder ]!

installSystemFolderOptions: systemFolder
	systemFolder
		defaultExtent: ( self calcSystemFolderExtentFor: self defaultSystemFolderExtent );
		backcolor: self defaultSystemFolderColor!

load
	"Loads the required packages into the image for the receiver. Does not remove any
	packages that should not be present"

	self basicLoad.
	SessionManager current saveImage
!

loadAndShrink
	"Loads the required packages into the image for the receiver. Also shrinks the image
	to remove packages that should not be present but does not compress the sources or save the image."

	self
		basicLoad;
		removeUnlistedPackages!

loadShrinkAndCompress
	"Loads the required packages into the image for the receiver. Also shrinks the image
	to remove packages that should not be present. Finishes up with a compress sources."

	self
		basicLoad;
		shrink.
	SourceManager default compressSources!

majorVersion
	"Answer the receiver's major version <Integer>"

	^versionMask >> 4!

minorVersion
	"Answer the receiver's minor version <Integer>"

	^versionMask bitAnd: 16r0F!

name
	"Answer the product name associated with the receiver"

	^self class productName!

packageNames
	"Answer the list of package names associated with the receiver"

	^self contents collect: [ :each | File splitStemFrom: each ]!

packages
	"Answer the list of package associated with the receiver"

	^( self packageNames collect: [ :each | Package manager packageNamed: each ] )
!

preShrink
	"Private - Perform any pre-shrinkage actions"!

printOn: aStream
	"Append a textual representation of the receiver to the <puttableStream> argument
	as a developer might want to see it."

	aStream 
		basicPrint: self;
		nextPut: $(;
		print: self name;
		nextPut: $,;
		print: self version;
		nextPut: $)!

productDetails
	"Answers the product details for the receiver"

	| array |
	array := VMLibrary default defaultProductDetails.
	8 < array size ifTrue: [ array := ( array , ( Array new: 8 ) ) copyFrom: 1 to: 8 ].
	^array
		at: 1 put: self fullName;
		at: 2 put: self name;
		at: 3 put: self version;
		at: 6 put: self shortProductName;
		at: 7 put: nil;
		at: 8 put: nil;
		yourself!

removeUnlistedPackages
	"Private - Removes the non-required packages from the image for the receiver. "

	| unwanted |
	unwanted := Package manager packages difference: self packages.
	unwanted do: [ :each | self uninstallPackage: each ]!

resizeSymbolTable
	Symbol resizeTable	"Resize the symbol table to suit the size of the development product."!

shortProductName
	"Answer the abbreviated product name"
	
	^self class shortProductName!

shrink
	"Removes the non-required packages from the image for the receiver. "

	self preShrink.
	self warnOfUnlistedContent.
	self removeUnlistedPackages.
	self shrinkEventsRegister.
	self shrinkHashedCollections.
	self foldLiterals.
	"Resize the symbol table to suit the size of the development product."
	self resizeSymbolTable!

shrinkEventsRegister
	Object._EventsRegister keys do: [ :each | each setEvents: each getEvents shrink ]!

shrinkHashedCollections
	Set primAllSubinstances do: [ :each | each shrink ]!

uninstallPackage: each 
	^each uninstall!

unlistedContentException
	^Error!

unlistedPrerequisites
	| all listed |
	all := self allPackages.
	listed := self packages.
	^all difference: listed!

version
	"Answer the receiver's version <Float>"

	^( self majorVersion + ( self minorVersion / 10 ) ) asFloat!

versionMask
	"Private - Answer the receiver's version mask"

	^versionMask!

versionMask: anInteger
	"Private - Initialise the receiver from anInteger version mask"

	versionMask := anInteger!

warnOfUnlistedContent
	| unlistedContent |
	unlistedContent := self unlistedPrerequisites.
	unlistedContent isEmpty 
		ifFalse: 
			[ self unlistedContentException 
				signal: 'The deployed image will include the following unlisted pre-requisite packages: ' 
						, unlistedContent displayString ]! !

!DolphinProduct categoriesForMethods!
allPackages!accessing!public! !
basicLoad!operations!private! !
beCurrent!operations!public! !
boot!operations!private! !
calcSystemFolderExtentFor:!helpers!private! !
contents!accessing!public! !
defaultSystemFolderColor!constants!private! !
defaultSystemFolderExtent!constants!private! !
displayOn:!printing!public! !
foldLiterals!private! !
fullName!accessing!public! !
installProductDetails!operations!private! !
installProductSounds!operations!private! !
installSystemFolderOptions!operations!private! !
installSystemFolderOptions:!private! !
load!operations!public! !
loadAndShrink!operations!public! !
loadShrinkAndCompress!operations!public! !
majorVersion!accessing!public! !
minorVersion!accessing!public! !
name!accessing!public! !
packageNames!accessing!public! !
packages!accessing!public! !
preShrink!private! !
printOn:!printing!public! !
productDetails!accessing!public! !
removeUnlistedPackages!operations!private! !
resizeSymbolTable!operations!public! !
shortProductName!accessing!public! !
shrink!operations!public! !
shrinkEventsRegister!operations!private! !
shrinkHashedCollections!operations!private! !
uninstallPackage:!operations!private! !
unlistedContentException!operations!public! !
unlistedPrerequisites!public! !
version!accessing!public! !
versionMask!accessing!private! !
versionMask:!accessing!initializing!private! !
warnOfUnlistedContent!operations!private! !
!

!DolphinProduct class methodsFor!

boot
	"Loads an instance of the receiver"

	self new boot!

current
	"Answer the singleton instance which represents the current product of this image"

	^Current!

icon
	"Answers an Icon that can be used to represent this class"

	^Smalltalk developmentSystem icon!

loadAndShrink
	"Makes the image an instance of the receiver"

	self new loadAndShrink!

new
	"Answers an instance of the receiver for this version of Dolphin"

	^self version: SessionManager current productVersion
!

productName
	"Answer the product name"
	
	^'Dolphin Smalltalk'!

release
	"Release an instance of the receiver"

	self new release!

shortProductName
	"Answer the abbreviated product name"
	
	^'Dolphin'!

version: version
	"Answers an instance of the receiver  with <Float> version"

	| versionMask |
	versionMask := ( version floor << 4 ) |  ( version fractionPart * 10 ) asInteger.
	^self versionMask: versionMask
!

versionMask: versionMask 
	"Private - Answers an instance of the receiver with <Integer> versionMask"

	^( super new )
		versionMask: versionMask;
		yourself! !

!DolphinProduct class categoriesForMethods!
boot!operations!public! !
current!accessing!public! !
icon!constants!public! !
loadAndShrink!operations!public! !
new!instance creation!public! !
productName!accessing!public! !
release!operations!public! !
shortProductName!accessing!public! !
version:!instance creation!public! !
versionMask:!instance creation!private! !
!

