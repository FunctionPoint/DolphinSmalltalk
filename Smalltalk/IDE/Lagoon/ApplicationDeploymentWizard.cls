"Filed out from Dolphin Smalltalk"!

ValueDialog subclass: #ApplicationDeploymentWizard
	instanceVariableNames: 'imageStripperClass imageFileName imageFilePath1 imageFilePath2 rootPackage runtimeSessionManagerClass stripRedundantMethods stripDeprecatedMethods stripShouldNotImplement stripRedundantPackages stripRedundantClasses preserveAspectSetters stripDuplicateStrings stripDuplicateBytecodes stripClassInfo retainInstVarNames stripClassGuids stripClassBuilder unused stripRedundantResources compileExternalStructures writeLogFile preStripScriptWorkspace preStripScriptErrors logFileName logReferencesToClasses stepsView stripSubclassResponsibility'
	classVariableNames: 'SaveImageOnDeploy'
	poolDictionaries: ''
	classInstanceVariableNames: ''!

ApplicationDeploymentWizard guid: ( GUID fromString: '{87b4c6a1-026e-11d3-9fd7-00a0cc3e4a32}' )!

ApplicationDeploymentWizard comment: 'ApplicationDeploymentWizard is a <dialogPresenter> used to edit the contents of an <ImageStripper> model.

Instance Variables:
	imageFileName		<TextPresenter> for the #imageFileName aspect
	rootPackage		<TextPresenter> for the #rootPackage aspect
	runtimeSessionManagerClass	<ChoicePresenter> for the #runtimeSessionManagerClass aspect
	stripRedundantMethods	<BooleanPresenter> for the #stripRedundantMethods aspect
	stripDeprecatedMethods	<BooleanPresenter> for the #stripDeprecatedMethods aspect
	stripShouldNotImplement	<BooleanPresenter> for the #stripShouldNotImplement aspect
	stripRedundantClasses	<BooleanPresenter> for the #stripRedundantClasses aspect
	preserveAspectSetters	<BooleanPresenter> for the #preserveAspectSetters aspect
	stripDuplicateStrings	<BooleanPresenter> for the #stripDuplicateStrings aspect
	stripDuplicateBytecodes	<BooleanPresenter> for the #stripDuplicateBytecodes aspect
	stripClassInfo		<BooleanPresenter> for the #stripClassInfo aspect
	retainInstVarNames		<BooleanPresenter> for the #retainInstVarNames aspect
	stripClassGuids		<BooleanPresenter> for the #stripClassGuids aspect
	stripClassBuilder		<BooleanPresenter> for the #stripClassBuilder aspect
	stripEmptyMethodDictionaries	<BooleanPresenter> for the #stripEmptyMethodDictionaries aspect
	stripRedundantResources	<BooleanPresenter> for the #stripRedundantResources aspect
	compileExternalStructures	<BooleanPresenter> for the #compileExternalStructures aspect
	writeLogFile		<BooleanPresenter> for the #writeLogFile aspect
	imageFilePath		<TextPresenter> for the #imageFilePath aspect
	preStripScript		<TextPresenter> for the #preStripScript aspect

Class Variables:
	SystemIcon		<UndefinedObject>

'!

!ApplicationDeploymentWizard categoriesForClass!MVP-Presenters! !

!ApplicationDeploymentWizard methodsFor!

accept
	"Accept any changes and perform a test compilation"

	preStripScriptWorkspace compileAll.
	self value preStripScript: preStripScriptWorkspace plainText
!

addToCommandRoute: route
	"Update the <OrderedCollection>, path, with the receiver's contribution to the command path
	held by the <CommandPolicy>, route. Answer self to have the command policy decide where
	to go next."

	"Implementation Note: We want to make sure that the Steps card view and the image stripper
	are always in the route"

	route
		appendTarget: stepsView;
		appendTarget: self model value;
		appendPresenter: self!

apply
	"Apply the changes cached in the receiver back to the original model. "
	
	self accept.
	super apply.!

browseForImageFileName
	"Browse for the name of the image file to create"

	| filename defaultExtension |
	defaultExtension := self defaultExtension.
	filename := imageFileName value.
	( filename isEmpty and: [ rootPackage value notNil ] )
		ifTrue: 
			[ "Suggest a sensible default name"
			defaultExtension := self value imageFileExtension.
			filename := File path: rootPackage value packageFileName extension: defaultExtension ].
	filename := ( FileSaveDialog on: filename )
				fileTypes: ( #( #( 'Image Files (*.img)' '*.img' ) ) copyWith: FileDialog allFilesType );
				defaultExtension: defaultExtension;
				caption: 'Choose target';
				showModal.
	filename notNil ifTrue: [ imageFileName value: filename ]!

canDeploy
	"Answer true if the receiver can currently deploy"

	| stripper |
	stripper := self value.
	^stripper rootPackage notNil and: [ stripper canDeploy ]!

createComponents
	"Create the presenters contained by the receiver"

	super createComponents.
	imageFileName := self add: TextPresenter new name: 'imageFileName'.
	imageFilePath1 := self add: TextPresenter new name: 'imageFilePath1'.
	imageFilePath2 := self add: TextPresenter new name: 'imageFilePath2'.
	rootPackage := self add: TextPresenter new name: 'rootPackage'.
	preStripScriptWorkspace := self add: Smalltalk developmentSystem workspaceClass new
				name: 'preStripScript'.
	preStripScriptErrors := self add: ValuePresenter new name: 'preStripScriptErrors'.
	imageStripperClass := self add: ChoicePresenter new name: 'imageStripperClass'.
	imageStripperClass choices: ImageStripper withAllSubclasses.
	runtimeSessionManagerClass := self add: ChoicePresenter new name: 'runtimeSessionManagerClass'.
	stripRedundantPackages := self add: BooleanPresenter new name: 'stripRedundantPackages'.
	stripRedundantClasses := self add: BooleanPresenter new name: 'stripRedundantClasses'.
	stripDeprecatedMethods := self add: BooleanPresenter new name: 'stripDeprecatedMethods'.
	stripShouldNotImplement := self add: BooleanPresenter new name: 'stripShouldNotImplement'.
	stripSubclassResponsibility := self add: BooleanPresenter new name: 'stripSubclassResponsibility'.
	stripRedundantMethods := self add: BooleanPresenter new name: 'stripRedundantMethods'.
	preserveAspectSetters := self add: BooleanPresenter new name: 'preserveAspectSetters'.
	stripDuplicateStrings := self add: BooleanPresenter new name: 'stripDuplicateStrings'.
	stripDuplicateBytecodes := self add: BooleanPresenter new name: 'stripDuplicateBytecodes'.
	compileExternalStructures := self add: BooleanPresenter new name: 'compileExternalStructures'.
	stripClassInfo := self add: BooleanPresenter new name: 'stripClassInfo'.
	retainInstVarNames := self add: BooleanPresenter new name: 'retainInstVarNames'.
	stripClassGuids := self add: BooleanPresenter new name: 'stripClassGuids'.
	stripClassBuilder := self add: BooleanPresenter new name: 'stripClassBuilder'.
	stripRedundantResources := self add: BooleanPresenter new name: 'stripRedundantResources'.
	writeLogFile := self add: BooleanPresenter new name: 'writeLogFile'.
	logFileName := self add: TextPresenter new name: 'logFileName'.
	logReferencesToClasses := self add: BooleanPresenter new name: 'logReferencesToClasses'!

createSchematicWiring
	"Create the trigger wiring for the receiver"
	
	super createSchematicWiring.
	imageStripperClass when: #valueChanged send: #onImageStripperClassChanged to: self.
	imageFileName when: #valueChanged send: #onImageFileNameChanged to: self.
	preStripScriptWorkspace when: #valueChanged send: #onPreStripScriptChanged to: self.

!

defaultExtension
	"Private - Answer the default extension to use for the image file"

	^runtimeSessionManagerClass value imageExtension!

deployApplication
	"Strips the image according to the receiver's model and deploys it to an image file.
	The development system will exit following this action"

	"Apply the current changes and save/strip the image"

	self ok.
	SessionManager inputState queueDeferredAction: [ self strip ]!

hasExistingLog
	"Answer true if the receiver has an existing log file"

	^self hasLog and: [ File exists: logFileName value ]!

hasLog
	"Answer true if the receiver currently has a log file selected"

	^self canDeploy & writeLogFile value!

help
	"Bring up a help page for this tool."

	SmalltalkSystem current openHelpTopicForTool: self!

model: anImageStripperValueModel
	"Connects the receiver to anImageStripperValueModel"

	super model: anImageStripperValueModel.
	self model when: #valueChanged send: #refreshContents to: self.
	self value: self value copy.
	!

onImageFileNameChanged
	"Private - The image file name has been changed. Update the imageFilePath field to show the full
	path of this"

	imageFilePath1 model notifyChanged.
	imageFilePath2 model notifyChanged.
	logFileName model notifyChanged.
!

onImageStripperClassChanged
	"Private - The image stripper class has been changed. Update the model with a new instance of this class"

	"See if there is an appropriate session manager subclass in the package"

	| newStripper package |
	package := rootPackage value.
	newStripper := ( imageStripperClass value new )
				rootPackage: package;
				yourself.
	self value: newStripper!

onViewOpened
	"Received when the receiver's view has been connected."

	super onViewOpened.

	"Locate the card view containing the steps. We need to cache this to add it
	to the command routing in #addToCommandRoute:."
	stepsView := self view viewNamed: 'Steps'.

	"Normally the user interface is validated after the view is shown. However, since we use
	#validateUserInterface to control the visibility of some views it's better to preempt this
	here."
	self validateUserInterface.
	self onImageFileNameChanged.

	"If deployable, make Deploy the default button"
	self canDeploy ifTrue: [ ( self view viewNamed: 'deploy' ) isDefault: true ]!

queryCommand: query
	"Private - Enters details about a potential command for the receiver into the 
	<CommandQuery>,  query."

	| command |
	command := query commandSymbol.
	command == #deployApplication
		ifTrue: 
			[ query isEnabled: self canDeploy.
			^true ].
	command == #showLog
		ifTrue: 
			[ query isEnabled: self hasExistingLog.
			^true ].
	^super queryCommand: query!

refreshContents
	"Private - Connects the receiver to an ImageStripper held in it's value model"

	| aspectBuffer |
	super onValueChanged.
	aspectBuffer := self value.
	imageFileName model: ( aspectBuffer aspectValue: #imageFileName ).
	imageFilePath1 model: ( aspectBuffer aspectValue: #imageFilePath ).
	imageFilePath2 model: imageFilePath1 model.
	rootPackage model: ( aspectBuffer aspectValue: #rootPackage ).
	imageStripperClass value: self value class.
	runtimeSessionManagerClass choices: self sessionManagerOrShellChoices.
	runtimeSessionManagerClass model: ( aspectBuffer aspectValue: #runtimeSessionManagerClass ).
	stripRedundantPackages model: ( aspectBuffer aspectValue: #stripRedundantPackages ).
	stripRedundantClasses model: ( aspectBuffer aspectValue: #stripRedundantClasses ).
	stripRedundantMethods model: ( aspectBuffer aspectValue: #stripRedundantMethods ).
	stripDeprecatedMethods model: ( aspectBuffer aspectValue: #stripDeprecatedMethods ).
	stripShouldNotImplement model: ( aspectBuffer aspectValue: #stripShouldNotImplement ).
	stripSubclassResponsibility model: ( aspectBuffer aspectValue: #stripSubclassResponsibility ).
	preserveAspectSetters model: ( aspectBuffer aspectValue: #preserveAspectSetters ).
	stripDuplicateStrings model: ( aspectBuffer aspectValue: #stripDuplicateStrings ).
	stripDuplicateBytecodes model: ( aspectBuffer aspectValue: #stripDuplicateBytecodes ).
	stripClassInfo model: ( aspectBuffer aspectValue: #stripClassInfo ).
	retainInstVarNames model: ( aspectBuffer aspectValue: #retainInstVarNames ).
	stripClassGuids model: ( aspectBuffer aspectValue: #stripClassGuids ).
	stripClassBuilder model: ( aspectBuffer aspectValue: #stripClassBuilder ).
	stripRedundantResources model: ( aspectBuffer aspectValue: #stripRedundantResources ).
	compileExternalStructures model: ( aspectBuffer aspectValue: #compileExternalStructures ).
	writeLogFile model: ( aspectBuffer aspectValue: #writeLogFile ).
	logFileName model: ( aspectBuffer aspectValue: #logFileName ).
	logReferencesToClasses model: ( aspectBuffer aspectValue: #logReferencesToClasses ).

	"Assign the pre-strip script. We want to silently compile the script to display errors using the
	standard syntax colouring mechanism. Unfortunately, due to the anomalous nature of SmalltalkWorkpace
	(which doesn't have a real model connection) we can't access the contents of the script until
	the view has been opened. At this point (when the receiver is starting up) the view is not yet
	present so we must queue the compilation as a deferred action. Horrid!!"
	preStripScriptWorkspace errorModel: preStripScriptErrors model.
	preStripScriptWorkspace evaluationContext: self value.
	
	[ preStripScriptWorkspace text: self value preStripScript.
	preStripScriptWorkspace compileAll ] 
			postToMessageQueue!

reset
	( MessageBox 
		confirm: 'All deployment options will be reset to their defaults and any current settings will be lost.

Are you sure you would like to continue?' ) 
			ifFalse: [ ^self ].
	self value: ( ( ImageStripper new )
				rootPackage: self value rootPackage;
				stripRedundantClasses: true;
				yourself )!

sessionManagerOrShellChoices
	| rootPackageAllClasses |
	rootPackageAllClasses := ( self model aspectValue: #rootPackage ) value classes.
	^( rootPackageAllClasses select: [ :each | each respondsTo: #installNew ] ) asSortedCollection!

showLog
	"displays the exsiting log sile written by a previous invocation of the receiver"

	EnvironmentBrowserShell show browseExecutableManifestFile: logFileName value!

strip
	"Private - Strips the image according to the receiver's image stripper
	and deploys it to an image file. The development system will exit 
	following this action"

	self class saveImageOnDeploy ifTrue: [ Smalltalk developmentSystem saveImage ].
	self value deploy!

validateUserInterface
	"Set the state of the receiver accordingly. This method is sent at judicious times
	in an attempt to ensure that the receivers state is up to date. "

	| hasRootPackage stripInfo |

	super validateUserInterface.

	"Check for root package"
	hasRootPackage := self value rootPackage notNil.
	stripRedundantClasses view isEnabled: hasRootPackage.
	stripRedundantPackages view isEnabled: hasRootPackage.
	stripRedundantResources view isEnabled: stripRedundantClasses value.
	hasRootPackage ifFalse: [ 
		stripRedundantPackages value: false.
		stripRedundantClasses value: false ].

	"When we are able to deploy show the image file on the first page"
	imageFilePath1 view isWindowVisible: self canDeploy.
	logFileName view isWindowVisible: self hasLog.

	"The preserve aspect setters option is only available if we are removing methods"
	preserveAspectSetters view isEnabled: stripRedundantMethods value.

	stripInfo := stripClassInfo value.
	retainInstVarNames view isEnabled: stripInfo.
	stripClassGuids view isEnabled: stripInfo.

	! !

!ApplicationDeploymentWizard categoriesForMethods!
accept!commands!public! !
addToCommandRoute:!commands!public! !
apply!commands!public! !
browseForImageFileName!commands!public! !
canDeploy!public!testing! !
createComponents!initializing!public! !
createSchematicWiring!initializing!public! !
defaultExtension!constants!private! !
deployApplication!commands!public! !
hasExistingLog!public!testing! !
hasLog!public!testing! !
help!commands!public! !
model:!accessing!public! !
onImageFileNameChanged!event handling!private! !
onImageStripperClassChanged!event handling!private! !
onViewOpened!event handling!public! !
queryCommand:!commands!private! !
refreshContents!accessing!private! !
reset!commands!public! !
sessionManagerOrShellChoices!accessing!private! !
showLog!commands!public! !
strip!commands!private! !
validateUserInterface!operations!public! !
!

!ApplicationDeploymentWizard class methodsFor!

defaultAdditionalAccelerators
	^super defaultAdditionalAccelerators , #( #( #help 'F1' ) )!

defaultModel
	"Answer a default model to be assigned to the receiver when it
	is initialized."

	^ImageStripper new asValue!

displayOn: aStream
	"Append, to aStream, a String whose characters are a representation of the receiver as a user
	would want to see it."

	aStream nextPutAll: 'Lagoon Deployment Wizard'!

icon
	"Answers an Icon that can be used to represent this class"

	^##( self ) defaultIcon!

initialize
	"Private - Initialize the receiver.

		self initialize.
	"

	SaveImageOnDeploy := true.
	Smalltalk developmentSystem registerTool: self!

publishedAspects
	"Answer a <LookupTable> of the <Aspect>s published the receiver."

	^super publishedAspects
		add: ( Aspect boolean: #saveImageOnDeploy );
		yourself!

resource_Default_view
	"Answer the literal data from which the 'Default view' resource can be reconstituted.
	DO NOT EDIT OR RECATEGORIZE THIS METHOD.

	If you wish to modify this resource evaluate:
	ViewComposer openOn: (ResourceIdentifier class: self selector: #resource_Default_view)
	"

	^#( #'!!STL' 4 788558 11 ##( Smalltalk.STBViewProxy ) ##( Smalltalk.DialogView ) 34 34 nil nil 8 #( 13369344 65536 ) 416 nil 655878 ##( Smalltalk.ThemeColor ) #dialog nil 5 nil 263494 1 ##( Smalltalk.Font ) nil true 524550 ##( Smalltalk.LOGFONTW ) 8 #[ 245 255 255 255 0 0 0 0 0 0 0 0 0 0 0 0 144 1 0 0 0 0 0 0 3 2 1 34 83 0 101 0 103 0 111 0 101 0 32 0 85 0 73 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 ] 193 nil nil 416 788230 ##( Smalltalk.BorderLayout ) 1 1 nil 410 ##( Smalltalk.ContainerView ) 34 15 nil 416 34 2 8 1140916224 393217 608 nil nil nil 7 nil nil nil 608 852230 ##( Smalltalk.FramingLayout ) 170 176 34 12 410 ##( Smalltalk.PushButton ) 34 20 nil 608 34 2 8 1140924416 1 736 nil 327686 ##( Smalltalk.Color ) #default nil 7 nil nil nil 736 nil 8 1962759008 1180998 4 ##( Smalltalk.CommandDescription ) #deployApplication 8 '&Deploy' 1 1 nil nil false nil nil nil 983302 ##( Smalltalk.MessageSequence ) 138 144 34 2 721670 ##( Smalltalk.MessageSend ) #createWindow: 34 1 787462 ##( Smalltalk.CreateWindow ) 262406 ##( Smalltalk.RECT ) 8 #[ 9 0 0 0 6 0 0 0 78 0 0 0 30 0 0 0 ] 193 768 8 '&Deploy' 736 962 #isEnabled: 8 #( false ) 736 3 8 #() 328198 ##( Smalltalk.Point ) 193 193 nil 29 1181766 2 ##( Smalltalk.FramingConstraints ) 1180678 ##( Smalltalk.FramingCalculation ) #fixedParentLeft 9 1218 #fixedViewLeft 139 1218 #fixedParentTop 1 1218 #fixedViewTop 49 410 ##( Smalltalk.PushButton ) 34 20 nil 608 34 2 8 1140924416 1 1296 nil 816 nil 7 nil nil nil 1296 nil 8 1962759008 850 #ok 8 '&Save Configuration' 1 1 nil nil false nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 86 1 0 0 6 0 0 0 206 1 0 0 30 0 0 0 ] 193 1328 8 '&Save Configuration' 1296 962 #isEnabled: 8 #( false ) 1296 3 8 #() 1154 193 193 nil 29 1186 1218 #fixedPreviousRight 11 1248 241 1264 1 1280 49 410 ##( Smalltalk.PushButton ) 34 20 nil 608 34 2 8 1140924416 1 1648 nil 816 nil 7 nil nil nil 1648 nil 8 1962759008 850 #reset 8 '&Reset' 1 1 nil nil false nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 16 1 0 0 6 0 0 0 81 1 0 0 30 0 0 0 ] 193 1680 8 '&Reset' 1648 962 #isEnabled: 8 #( false ) 1648 3 8 #() 1154 193 193 nil 29 1186 1218 #fixedViewRight -129 1218 #fixedParentRight -429 1264 1 1280 49 410 ##( Smalltalk.PushButton ) 34 20 nil 608 34 2 8 1140924416 1 2016 nil 816 nil 7 nil nil nil 2016 nil 8 1962759008 850 #previousCard 8 '< &Back' 1 1 nil nil false nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 108 0 0 0 6 0 0 0 173 0 0 0 30 0 0 0 ] 193 2048 8 '< &Back' 2016 962 #isEnabled: 8 #( false ) 2016 3 8 #() 1154 193 193 nil 29 1186 1218 #relativeParentWidth 524806 ##( Smalltalk.Fraction ) 15 75 1248 131 1264 1 1280 49 410 ##( Smalltalk.PushButton ) 34 20 nil 608 34 2 8 1140924416 1 2400 nil 816 nil 7 nil nil nil 2400 nil 8 1962759008 850 #cancel 8 'Cancel' 1 1 nil nil false nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 221 1 0 0 6 0 0 0 34 2 0 0 30 0 0 0 ] 193 2432 8 'Cancel' 2400 3 8 #() 1154 193 193 nil 29 1186 1984 -137 2000 -11 1264 1 1280 49 410 ##( Smalltalk.PushButton ) 34 20 nil 608 34 2 8 1140924416 1 2704 nil 816 nil 7 nil nil nil 2704 nil 8 1962759008 850 #nextCard 8 '&Next >' 1 1 nil nil false nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 178 0 0 0 6 0 0 0 243 0 0 0 30 0 0 0 ] 193 2736 8 '&Next >' 2704 962 #isEnabled: 8 #( false ) 2704 3 8 #() 1154 193 193 nil 29 1186 1632 11 1248 131 1264 1 1280 49 170 192 34 2 736 8 'deploy' 590342 ##( Smalltalk.Rectangle ) 1154 11 13 1154 11 11 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 105 1 0 0 47 2 0 0 145 1 0 0 ] 193 640 8 'Buttons' 608 3 34 6 736 2016 2704 1648 1296 2400 1154 193 193 nil 27 nil nil 410 ##( Smalltalk.WizardCardContainer ) 34 15 nil 416 34 2 8 1140850688 393217 3328 nil nil nil 7 nil nil nil 3328 656710 1 ##( Smalltalk.CardLayout ) 138 144 34 9 721414 ##( Smalltalk.Association ) 3 410 ##( Smalltalk.ContainerView ) 34 15 nil 3328 34 2 8 1140850688 131073 3488 nil nil nil 5 nil nil nil 3488 674 170 176 34 26 410 ##( Smalltalk.TextEdit ) 34 16 nil 3488 34 2 8 1140850688 262145 3600 nil nil nil 5 nil nil nil 3600 nil 8 1962751712 852486 ##( Smalltalk.NullConverter ) nil nil 1 898 138 144 34 3 962 #createWindow: 34 1 1010 1042 8 #[ 220 0 0 0 42 1 0 0 246 1 0 0 62 1 0 0 ] 193 3632 nil 3600 962 #isEnabled: 8 #( false ) 3600 962 #setMarginWidths: 34 1 8 #( 3 3 ) 3600 3 8 #() 1154 193 193 nil 27 1186 1232 441 2000 -109 1264 597 1280 41 410 ##( Smalltalk.PushButton ) 34 20 nil 3488 34 2 8 1140924416 1 3968 nil 816 nil 5 nil nil nil 3968 nil 8 1962759008 850 #browseForImageFileName 8 '...' 1 1 nil nil false nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 0 2 0 0 75 0 0 0 24 2 0 0 95 0 0 0 ] 193 4000 8 '...' 3968 962 #isEnabled: 8 #( false ) 3968 3 8 #() 1154 193 193 nil 29 1186 1984 -47 2000 -41 1264 151 1280 41 410 ##( Smalltalk.CheckBox ) 34 16 nil 3488 34 2 8 1140924451 1 4304 721990 2 ##( Smalltalk.ValueHolder ) nil nil 1114118 ##( Smalltalk.NeverSearchPolicy ) true nil nil 5 nil nil nil 4304 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 30 0 0 0 70 1 0 0 155 0 0 0 90 1 0 0 ] 193 4336 8 'Log &class references' 4304 3 8 #() 1154 193 193 nil 27 1186 1232 61 1248 251 1264 653 1280 41 410 ##( Smalltalk.PushButton ) 34 20 nil 3488 34 2 8 1140924416 1 4656 nil 816 nil 5 nil nil nil 4656 nil 8 1962759008 850 #showLog 8 'S&how it' 1 1 nil nil false nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 220 0 0 0 70 1 0 0 33 1 0 0 92 1 0 0 ] 193 4688 8 'S&how it' 4656 962 #isEnabled: 8 #( false ) 4656 3 8 #() 1154 193 193 nil 29 1186 1232 441 1248 139 1264 653 1280 45 410 ##( Smalltalk.TextEdit ) 34 16 nil 3488 34 2 8 1140916352 1025 4992 nil 816 nil 5 nil nil nil 4992 nil 8 1962751712 3682 nil nil 1 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 215 0 0 0 75 0 0 0 246 1 0 0 95 0 0 0 ] 193 5024 nil 4992 962 #setMarginWidths: 34 1 8 #( 3 3 ) 4992 3 8 #() 1154 193 193 nil 27 1186 1232 431 2000 -109 1264 151 1280 41 410 ##( Smalltalk.GroupBox ) 34 14 nil 3488 34 2 8 1140850695 65 5312 nil 816 nil 5 nil nil nil 5312 nil 8 1962759008 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 1 0 0 0 133 0 0 0 44 2 0 0 233 0 0 0 ] 193 5344 8 '' 5312 3 8 #() 1154 193 193 nil 27 1186 1232 3 2000 -1 1264 267 1280 201 410 ##( Smalltalk.StaticText ) 34 16 nil 3488 34 2 8 1140850944 1 5584 nil nil nil 5 nil nil nil 5584 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 15 0 0 0 70 0 0 0 209 0 0 0 110 0 0 0 ] 193 5616 nil 5584 962 #text: 34 1 8 'What is the name of the &image file to which the stripped image will be saved?
' 5584 3 8 #() 1154 193 193 nil 27 1186 1232 31 1248 389 1264 141 1280 81 410 ##( Smalltalk.StaticText ) 34 16 nil 3488 34 2 8 1140850944 1 5904 nil nil nil 5 nil nil nil 5904 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 16 0 0 0 241 0 0 0 24 2 0 0 30 1 0 0 ] 193 5936 nil 5904 962 #text: 34 1 8 'The deployment process can write an XML log file that describes the deployment actions performed and includes a manifest of the classes and methods remaining in the image. The manifest can be used to browse the contents of the application and may be useful for debugging deployment problems.' 5904 3 8 #() 1154 193 193 nil 27 1186 1232 33 2000 -41 1264 477 1280 117 410 ##( Smalltalk.StaticText ) 34 16 nil 3488 34 2 8 1140850944 1 6224 nil nil nil 5 nil nil nil 6224 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 21 0 0 0 187 0 0 0 238 0 0 0 219 0 0 0 ] 193 6256 nil 6224 962 #text: 34 1 8 'Choose the main Shell class or, alternatively, a subclass of &RuntimeSessionManager to install.' 6224 3 8 #() 1154 193 193 nil 27 1186 1232 43 1248 435 1264 375 1280 85 410 ##( Smalltalk.CheckBox ) 34 16 nil 3488 34 2 8 1140924451 1 6544 4370 nil nil 4416 true nil nil 5 nil nil nil 6544 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 30 0 0 0 42 1 0 0 155 0 0 0 62 1 0 0 ] 193 6576 8 'Write &log file' 6544 3 8 #() 1154 193 193 nil 27 1186 1232 61 1248 251 1264 597 1280 41 410 ##( Smalltalk.StaticText ) 34 16 nil 3488 34 2 8 1140850944 1 6848 nil nil nil 5 nil nil nil 6848 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 16 0 0 0 148 0 0 0 23 2 0 0 183 0 0 0 ] 193 6880 nil 6848 962 #text: 34 1 8 'When deployed, an image will usually contain no development classes and a runtime session manager will be installed instead of the existing development session manager.' 6848 3 8 #() 1154 193 193 nil 27 1186 1232 33 2000 -43 1264 297 1280 71 410 ##( Smalltalk.ContainerView ) 34 15 nil 3488 34 2 8 1140850688 131073 7168 nil 816 nil 5 nil nil nil 7168 578 19 1 nil nil 410 ##( Smalltalk.ImageView ) 34 21 nil 7168 34 2 8 1140850944 1 7248 4370 nil false 1376774 ##( Smalltalk.PluggableSearchPolicy ) 459270 ##( Smalltalk.Message ) #= 8 #() 7362 #hash 8 #() 787206 ##( Smalltalk.GdiplusImage ) nil true 2032390 ##( Smalltalk.GdiplusImageFromFileInitializer ) nil 8 'Resources\LagoonLogo.bmp' 1703942 ##( Smalltalk.InstallRelativeFileLocator ) 802 #face3d nil 5 nil nil nil 7248 nil 8 4294902547 3682 nil nil nil 7456 #scale 1 nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 245 1 0 0 5 0 0 0 40 2 0 0 55 0 0 0 ] 193 7280 nil 7248 962 #text: 34 1 8 'Graphic' 7248 3 8 #() 1154 193 193 nil 27 nil 410 ##( Smalltalk.RichTextEdit ) 34 18 nil 7168 34 2 8 1140855108 1 7808 nil 816 nil 5 nil nil nil 7808 nil 8 1463894896 3682 nil nil 41 nil 655622 ##( Smalltalk.EDITSTREAM ) 8 #[ 0 0 0 0 0 0 0 0 160 0 185 4 0 0 0 0 0 0 0 0 ] 898 138 144 34 4 962 #createWindow: 34 1 1010 1042 8 #[ 15 0 0 0 5 0 0 0 236 1 0 0 55 0 0 0 ] 193 7840 nil 7808 962 #text: 34 1 524550 ##( Smalltalk.RichText ) 8 '{\urtf1\ansi\ansicpg1252\deff0\deflang2057{\fonttbl{\f0\fswiss\fprq2\fcharset0 Segoe UI;}}
\viewkind4\uc1\pard\f0\fs16 Step 2: \par
\par
Choose an Image File and RuntimeSessionManager\par
\par
\par
\par
}
' 7808 962 #textLimit: 8 #( 1073741823 ) 7808 962 #resetCharFormat 8 #() 7808 3 8 #() 1154 193 193 nil 27 170 192 8 #() 3090 1154 31 11 1154 11 11 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 60 0 0 0 ] 193 7200 8 'Heading' 7168 3 34 2 7808 7248 1154 193 193 nil 27 1186 1232 1 2000 1 1264 1 1280 121 410 ##( Smalltalk.ComboBox ) 34 17 nil 3488 34 2 8 1144063491 1025 8528 590662 2 ##( Smalltalk.ListModel ) 138 144 8272 nil 1310726 ##( Smalltalk.IdentitySearchPolicy ) 816 nil 5 nil nil nil 8528 nil 8 1962368288 ##( Smalltalk.BasicListAbstract ) 8 #() 401 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 247 0 0 0 192 0 0 0 247 1 0 0 156 1 0 0 ] 193 8560 8 '' 8528 3 8 #() 1154 193 193 nil 27 1186 1232 495 2000 -107 1264 385 1280 47 170 192 34 12 4992 8 'imageFileName' 6544 8 'writeLogFile' 8528 8 'runtimeSessionManagerClass' 3600 8 'logFileName' 4656 8 'showLog' 4304 8 'logReferencesToClasses' nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 103 1 0 0 ] 193 3520 8 'Step 2' 3488 1 34 13 7168 5584 4992 3968 6848 6224 8528 5904 6544 4304 3600 4656 5312 1154 193 193 nil 27 3458 5 410 ##( Smalltalk.ContainerView ) 34 15 nil 3328 34 2 8 1140850688 131073 9216 nil nil nil 5 nil nil nil 9216 674 170 176 34 12 410 ##( Smalltalk.StaticText ) 34 16 nil 9216 34 2 8 1140850944 1 9328 nil nil nil 5 nil nil nil 9328 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 15 0 0 0 85 0 0 0 246 1 0 0 180 0 0 0 ] 193 9360 nil 9328 962 #text: 34 1 8 'Deployment is based on a root package in order to best determine the redundant objects in the image that can be removed. Note also that the deployment configuration will be saved in the root package.

Currently the deployment is configured to use the following root package. To choose a different root package you should re-launch the wizard from the Package (or System) browser with the appropriate package selected.' 9328 3 8 #() 1154 193 193 nil 27 1186 1232 31 2000 -109 1264 171 1280 191 410 ##( Smalltalk.CheckBox ) 34 16 nil 9216 34 2 8 1140924451 1 9648 4370 nil nil 4416 true nil nil 5 nil nil nil 9648 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 29 0 0 0 43 1 0 0 193 0 0 0 67 1 0 0 ] 193 9680 8 'Remove redundant &packages' 9648 3 8 #() 1154 193 193 nil 27 1186 1232 59 1248 381 1264 599 1280 49 410 ##( Smalltalk.StaticText ) 34 16 nil 9216 34 2 8 1140850944 1 9952 nil nil nil 5 nil nil nil 9952 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 14 0 0 0 249 0 0 0 247 1 0 0 47 1 0 0 ] 193 9984 nil 9952 962 #text: 34 1 8 'The code removal process is most effective if begun by removing redundant packages. Selecting this option (recommended) will uninstall any packages that are not pre-requisites of the root package above.' 9952 3 8 #() 1154 193 193 nil 27 1186 1232 29 2000 -107 1264 499 1280 109 410 ##( Smalltalk.ContainerView ) 34 15 nil 9216 34 2 8 1140850688 131073 10272 nil 816 nil 5 nil nil nil 10272 578 19 1 nil nil 410 ##( Smalltalk.ImageView ) 34 21 nil 10272 34 2 8 1140850944 1 10352 4370 nil false 7330 7362 #= 8 #() 7362 #hash 7424 7442 nil true 7474 nil 8 'Resources\LagoonLogo.bmp' 7536 7552 nil 5 nil nil nil 10352 nil 8 4294902547 3682 nil nil nil 10496 #scale 1 nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 245 1 0 0 5 0 0 0 40 2 0 0 55 0 0 0 ] 193 10384 nil 10352 962 #text: 34 1 8 'Graphic' 10352 3 8 #() 1154 193 193 nil 27 nil 410 ##( Smalltalk.RichTextEdit ) 34 18 nil 10272 34 2 8 1140855108 1 10784 nil 816 nil 5 nil nil nil 10784 nil 8 1463894896 3682 nil nil 41 nil 7906 8 #[ 0 0 0 0 0 0 0 0 160 0 185 4 0 0 0 0 0 0 0 0 ] 898 138 144 34 4 962 #createWindow: 34 1 1010 1042 8 #[ 15 0 0 0 5 0 0 0 236 1 0 0 55 0 0 0 ] 193 10816 nil 10784 962 #text: 34 1 8114 8 '{\urtf1\ansi\ansicpg1252\deff0\deflang2057{\fonttbl{\f0\fswiss\fprq2\fcharset0 Segoe UI;}}
\viewkind4\uc1\pard\f0\fs16 Step 3:\par
\par
Configure how the ImageStripper removes unwanted packages\par
\par
\par
\par
}
' 10784 962 #textLimit: 8 #( 1073741823 ) 10784 962 #resetCharFormat 8208 10784 3 8 #() 1154 193 193 nil 27 170 192 8272 3090 1154 31 11 1154 11 11 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 60 0 0 0 ] 193 10304 8 'Heading' 10272 3 34 2 10784 10352 1154 193 193 nil 27 1186 1232 1 2000 1 1264 1 1280 121 410 ##( Smalltalk.StaticText ) 34 16 nil 9216 34 2 8 1140850944 1 11440 nil nil nil 5 nil nil nil 11440 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 40 0 0 0 194 0 0 0 140 0 0 0 214 0 0 0 ] 193 11472 nil 11440 962 #text: 34 1 8 'Root package:' 11440 3 8 #() 1154 193 193 nil 27 1186 1232 81 1248 201 1264 389 1280 41 410 ##( Smalltalk.StaticText ) 34 16 nil 9216 34 2 8 1140850944 262145 11760 nil nil nil 5 nil nil nil 11760 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 180 0 0 0 194 0 0 0 247 1 0 0 214 0 0 0 ] 193 11792 nil 11760 962 #text: 34 1 8 '' 11760 3 8 #() 1154 193 193 nil 27 1186 1232 361 2000 -107 1264 389 1280 41 170 192 34 4 11760 8 'rootPackage' 9648 8 'stripRedundantPackages' nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 103 1 0 0 ] 193 9248 8 'Step 3' 9216 1 34 6 10272 9328 11440 11760 9952 9648 1154 193 193 nil 27 3458 7 410 ##( Smalltalk.ContainerView ) 34 15 nil 3328 34 2 8 1140850688 131073 12336 nil nil nil 5 nil nil nil 12336 674 170 176 34 24 410 ##( Smalltalk.StaticText ) 34 16 nil 12336 34 2 8 1140850944 1 12448 nil nil nil 5 nil nil nil 12448 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 14 0 0 0 74 0 0 0 16 2 0 0 108 0 0 0 ] 193 12480 nil 12448 962 #text: 34 1 8 'The deployment process automatically removes some classes, such as those used only for development. You can also ask for other redundant classes and resources to be removed (recommended).' 12448 3 8 #() 1154 193 193 nil 27 1186 1232 29 2000 -57 1264 133 1280 85 410 ##( Smalltalk.StaticText ) 34 16 nil 12336 34 2 8 1140850944 1 12768 nil nil nil 5 nil nil nil 12768 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 14 0 0 0 157 0 0 0 29 2 0 0 217 0 0 0 ] 193 12800 nil 12768 962 #text: 34 1 8 'Given a set of of classes that have been determined to be required in the application, it is then possible to determine the methods that can should never be called so that these can be removed. This step may inadvertently remove some methods that are only called reflectively, i.e. by #perform:. Aspect setting methods are commonly invoked in this manner and you can opt to forcibly preserve these.' 12768 3 8 #() 1154 193 193 nil 27 1186 1232 29 2000 -31 1218 #fixedPreviousBottom 51 1280 121 410 ##( Smalltalk.StaticText ) 34 16 nil 12336 34 2 8 1140850944 1 13104 nil nil nil 5 nil nil nil 13104 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 14 0 0 0 12 1 0 0 41 2 0 0 36 1 0 0 ] 193 13136 nil 13104 962 #text: 34 1 8 'Some methods which may not be identified as redundant can also be removed.' 13104 3 8 #() 1154 193 193 nil 27 1186 1232 29 2000 -7 13088 49 1280 49 410 ##( Smalltalk.CheckBox ) 34 16 nil 12336 34 2 8 1140924451 1 13424 4370 nil nil 4416 false nil nil 5 nil nil nil 13424 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 54 1 0 0 36 1 0 0 9 2 0 0 60 1 0 0 ] 193 13456 8 'Remove #shouldNot&Implement methods' 13424 3 8 #() 1154 193 193 nil 27 1186 1632 81 1248 471 1218 #fixedPreviousTop 1 1280 49 410 ##( Smalltalk.CheckBox ) 34 16 nil 12336 34 2 8 1140924451 1 13744 4370 nil nil 4416 false nil nil 5 nil nil nil 13744 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 30 0 0 0 36 1 0 0 250 0 0 0 60 1 0 0 ] 193 13776 8 'Remove #&deprecated methods' 13744 3 8 #() 1154 193 193 nil 27 1186 1232 61 1248 481 13088 1 1280 49 410 ##( Smalltalk.CheckBox ) 34 16 nil 12336 34 2 8 1140924451 1 14048 4370 nil nil 4416 true nil nil 5 nil nil nil 14048 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 54 1 0 0 108 0 0 0 9 2 0 0 132 0 0 0 ] 193 14080 8 'Remove redundant &resources' 14048 3 8 #() 1154 193 193 nil 27 1186 1632 81 1248 471 13728 1 1280 49 410 ##( Smalltalk.CheckBox ) 34 16 nil 12336 34 2 8 1140924451 1 14352 4370 nil nil 4416 false nil nil 5 nil nil nil 14352 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 30 0 0 0 66 1 0 0 250 0 0 0 90 1 0 0 ] 193 14384 8 'Remove #&subclassResponsibility methods' 14352 3 8 #() 1154 193 193 nil 27 1186 1232 61 1248 481 13088 13 1280 49 410 ##( Smalltalk.CheckBox ) 34 16 nil 12336 34 2 8 1140924451 1 14656 4370 nil nil 4416 false nil nil 5 nil nil nil 14656 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 30 0 0 0 220 0 0 0 250 0 0 0 244 0 0 0 ] 193 14688 8 'Remove redundant &methods' 14656 3 8 #() 1154 193 193 nil 27 1186 1232 61 1248 481 13088 7 1280 49 410 ##( Smalltalk.CheckBox ) 34 16 nil 12336 34 2 8 1140924451 1 14960 4370 nil nil 4416 true nil nil 5 nil nil nil 14960 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 30 0 0 0 108 0 0 0 250 0 0 0 132 0 0 0 ] 193 14992 8 'Remove redundant &classes' 14960 3 8 #() 1154 193 193 nil 27 1186 1232 61 1248 481 13088 1 1280 49 410 ##( Smalltalk.ContainerView ) 34 15 nil 12336 34 2 8 1140850688 131073 15264 nil 816 nil 5 nil nil nil 15264 578 19 1 nil nil 410 ##( Smalltalk.ImageView ) 34 21 nil 15264 34 2 8 1140850944 1 15344 4370 nil false 7330 7362 #= 8 #() 7362 #hash 7424 7442 nil true 7474 nil 8 'Resources\LagoonLogo.bmp' 7536 7552 nil 5 nil nil nil 15344 nil 8 4294902547 3682 nil nil nil 15488 #scale 1 nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 245 1 0 0 5 0 0 0 40 2 0 0 55 0 0 0 ] 193 15376 nil 15344 962 #text: 34 1 8 'Graphic' 15344 3 8 #() 1154 193 193 nil 27 nil 410 ##( Smalltalk.RichTextEdit ) 34 18 nil 15264 34 2 8 1140855108 1 15776 nil 816 nil 5 nil nil nil 15776 nil 8 1463894896 3682 nil nil 41 nil 7906 8 #[ 0 0 0 0 0 0 0 0 160 0 185 4 0 0 0 0 0 0 0 0 ] 898 138 144 34 4 962 #createWindow: 34 1 1010 1042 8 #[ 15 0 0 0 5 0 0 0 236 1 0 0 55 0 0 0 ] 193 15808 nil 15776 962 #text: 34 1 8114 8 '{\urtf1\ansi\ansicpg1252\deff0\deflang2057{\fonttbl{\f0\fswiss\fprq2\fcharset0 Segoe UI;}}
\viewkind4\uc1\pard\f0\fs16 Step 4:\par
\par
Configure how the ImageStripper removes unwanted classes and methods\par
\par
\par
\par
}
' 15776 962 #textLimit: 8 #( 1073741823 ) 15776 962 #resetCharFormat 8208 15776 3 8 #() 1154 193 193 nil 27 170 192 8272 3090 1154 31 11 1154 11 11 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 60 0 0 0 ] 193 15296 8 'Heading' 15264 3 34 2 15776 15344 1154 193 193 nil 27 1186 1232 1 2000 1 1264 1 1280 121 410 ##( Smalltalk.CheckBox ) 34 16 nil 12336 34 2 8 1140924451 1 16432 4370 nil nil 4416 false nil nil 5 nil nil nil 16432 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 54 1 0 0 220 0 0 0 9 2 0 0 244 0 0 0 ] 193 16464 8 'Preserve &aspect set methods' 16432 3 8 #() 1154 193 193 nil 27 1186 1632 81 1248 471 13728 1 1280 49 410 ##( Smalltalk.GroupBox ) 34 14 nil 12336 34 2 8 1140850695 65 16736 nil 816 nil 5 nil nil nil 16736 nil 8 1962759008 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 247 255 255 255 140 0 0 0 54 2 0 0 254 0 0 0 ] 193 16768 8 '' 16736 3 8 #() 1154 193 193 nil 27 1186 1232 -17 2000 19 1264 281 1280 229 170 192 34 14 13744 8 'stripDeprecatedMethods' 14656 8 'stripRedundantMethods' 13424 8 'stripShouldNotImplement' 14960 8 'stripRedundantClasses' 16432 8 'preserveAspectSetters' 14352 8 'stripSubclassResponsibility' 14048 8 'stripRedundantResources' nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 103 1 0 0 ] 193 12368 8 'Step 4' 12336 1 34 12 15264 12448 14960 14048 12768 14656 16432 13104 13744 13424 14352 16736 1154 193 193 nil 27 3458 9 410 ##( Smalltalk.ContainerView ) 34 15 nil 3328 34 2 8 1140850688 131073 17344 nil nil nil 5 nil nil nil 17344 674 170 176 34 12 410 ##( Smalltalk.StatusBar ) 34 21 nil 17344 34 2 8 1140850700 1 17456 nil nil nil 5 nil 498 nil true 530 8 #[ 243 255 255 255 0 0 0 0 0 0 0 0 0 0 0 0 144 1 0 0 0 0 0 0 3 2 1 0 65 0 114 0 105 0 97 0 108 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 ] 193 nil nil 17456 nil 8 1962556608 170 192 34 2 853830 1 ##( Smalltalk.StatusBarItem ) 8193 -1 17456 nil ##( Smalltalk.BasicListAbstract ) ##( Smalltalk.IconicListAbstract ) nil 8 'preStripScriptErrors' nil nil nil 138 144 34 1 17632 1115206 1 ##( Smalltalk.StatusBarNullItem ) 8705 1 17456 nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 15 0 0 0 29 1 0 0 26 2 0 0 49 1 0 0 ] 193 17488 8 '' 17456 3 8 #() 1154 193 193 nil 29 1186 1232 31 2000 -37 1264 571 1280 41 410 ##( Smalltalk.PushButton ) 34 20 nil 17344 34 2 8 1140924416 1 17920 nil 816 nil 5 nil nil nil 17920 nil 8 1962759008 850 #editCustomOptions 8 'Custom &Options' 1 1 nil nil false nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 184 1 0 0 67 1 0 0 33 2 0 0 92 1 0 0 ] 193 17952 8 'Custom &Options' 17920 962 #isEnabled: 8 #( false ) 17920 3 8 #() 1154 193 193 nil 29 1186 1232 881 1248 211 1264 647 1280 51 410 ##( Smalltalk.ReferenceView ) 34 14 nil 17344 34 2 8 1140850688 131073 18256 nil nil nil 5 nil nil nil 18256 1180230 1 ##( Smalltalk.ResourceIdentifier ) ##( Smalltalk.SmalltalkWorkspace ) #resource_Default_view nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 16 0 0 0 163 0 0 0 24 2 0 0 27 1 0 0 ] 193 18288 8 '' 18256 3 8208 1154 193 193 nil 27 1186 1232 33 2000 -41 1264 327 1280 241 410 ##( Smalltalk.ContainerView ) 34 15 nil 17344 34 2 8 1140850688 131073 18528 nil 816 nil 5 nil nil nil 18528 578 19 1 nil nil 410 ##( Smalltalk.ImageView ) 34 21 nil 18528 34 2 8 1140850944 1 18608 4370 nil false 7330 7362 #= 8 #() 7362 #hash 7424 7442 nil true 7474 nil 8 'Resources\LagoonLogo.bmp' 7536 7552 nil 5 nil nil nil 18608 nil 8 4294902547 3682 nil nil nil 18752 #scale 1 nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 245 1 0 0 5 0 0 0 40 2 0 0 55 0 0 0 ] 193 18640 nil 18608 962 #text: 34 1 8 'Graphic' 18608 3 8 #() 1154 193 193 nil 27 nil 410 ##( Smalltalk.RichTextEdit ) 34 18 nil 18528 34 2 8 1140855108 1 19040 nil 816 nil 5 nil nil nil 19040 nil 8 1463894896 3682 nil nil 41 nil 7906 8 #[ 0 0 0 0 0 0 0 0 160 0 185 4 0 0 0 0 0 0 0 0 ] 898 138 144 34 4 962 #createWindow: 34 1 1010 1042 8 #[ 15 0 0 0 5 0 0 0 236 1 0 0 55 0 0 0 ] 193 19072 nil 19040 962 #text: 34 1 8114 8 '{\urtf1\ansi\ansicpg1252\deff0\deflang2057{\fonttbl{\f0\fswiss\fprq2\fcharset0 Segoe UI;}}
\viewkind4\uc1\pard\f0\fs16 Step 7:\par
\par
Configure any additional actions using a Pre-Strip Script and Custom options\par
\par
}
' 19040 962 #textLimit: 8 #( 1073741823 ) 19040 962 #resetCharFormat 8208 19040 3 8 #() 1154 193 193 nil 27 170 192 8272 3090 1154 31 11 1154 11 11 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 60 0 0 0 ] 193 18560 8 'Heading' 18528 3 34 2 19040 18608 1154 193 193 nil 27 1186 1232 1 2000 1 1264 1 1280 121 410 ##( Smalltalk.StaticText ) 34 16 nil 17344 34 2 8 1140850944 1 19696 nil nil nil 5 nil nil nil 19696 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 16 0 0 0 66 0 0 0 24 2 0 0 156 0 0 0 ] 193 19728 nil 19696 962 #text: 34 1 8 'In some situations you may wish to specify actions that take place before the deployment process starts. You can do this using the pre-deployment script below. This script is also helpful when setting up custom ImageStrippers that have configuration options that are not catered for directly by this wizard.

Note: In the workspace below, the evaluation context, "self" is the ImageStripper. 
Use Accept to test compile your changes.' 19696 3 8 #() 1154 193 193 nil 27 1186 1232 33 2000 -41 1264 125 1280 197 410 ##( Smalltalk.StaticText ) 34 16 nil 17344 34 2 8 1140850944 1 20016 nil nil nil 5 nil nil nil 20016 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 15 0 0 0 63 1 0 0 154 1 0 0 98 1 0 0 ] 193 20048 nil 20016 962 #text: 34 1 8 'Some ImageStrippers allow custom configuration in addition to that available in this wizard. Click here to edit these custom options:' 20016 3 8 #() 1154 193 193 nil 27 1186 1232 31 1248 791 1264 639 1280 71 170 192 34 2 18256 8 'preStripScript' nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 103 1 0 0 ] 193 17376 8 'Step 7' 17344 1 34 6 18528 19696 18256 17456 20016 17920 1154 193 193 nil 27 3458 11 410 ##( Smalltalk.ContainerView ) 34 15 nil 3328 34 2 8 1140850688 131073 20576 nil nil nil 5 nil nil nil 20576 674 170 176 34 18 410 ##( Smalltalk.ContainerView ) 34 15 nil 20576 34 2 8 1140850688 131073 20688 nil 816 nil 5 nil nil nil 20688 578 19 1 nil nil 410 ##( Smalltalk.ImageView ) 34 21 nil 20688 34 2 8 1140850944 1 20768 4370 nil false 7330 7362 #= 8 #() 7362 #hash 7424 7442 nil true 7474 nil 8 'Resources\LagoonLogo.bmp' 7536 7552 nil 5 nil nil nil 20768 nil 8 4294902547 3682 nil nil nil 20912 #scale 1 nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 245 1 0 0 5 0 0 0 40 2 0 0 55 0 0 0 ] 193 20800 nil 20768 962 #text: 34 1 8 'Graphic' 20768 3 8 #() 1154 193 193 nil 27 nil 410 ##( Smalltalk.RichTextEdit ) 34 18 nil 20688 34 2 8 1140855108 1 21200 nil 816 nil 5 nil nil nil 21200 nil 8 1463894896 3682 nil nil 41 nil 7906 8 #[ 0 0 0 0 0 0 0 0 160 0 185 4 0 0 0 0 0 0 0 0 ] 898 138 144 34 4 962 #createWindow: 34 1 1010 1042 8 #[ 15 0 0 0 5 0 0 0 236 1 0 0 55 0 0 0 ] 193 21232 nil 21200 962 #text: 34 1 8114 8 '{\urtf1\ansi\ansicpg1252\deff0\deflang2057{\fonttbl{\f0\fswiss\fprq2\fcharset0 Segoe UI;}}
\viewkind4\uc1\pard\f0\fs16 Step 5:\par
\par
Decide what meta-level information is required at runtime\par
\par
\par
\par
}
' 21200 962 #textLimit: 8 #( 1073741823 ) 21200 962 #resetCharFormat 8208 21200 3 8 #() 1154 193 193 nil 27 170 192 8272 3090 1154 31 11 1154 11 11 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 60 0 0 0 ] 193 20720 8 'Heading' 20688 3 34 2 21200 20768 1154 193 193 nil 27 1186 1232 1 2000 1 1264 1 1280 121 410 ##( Smalltalk.GroupBox ) 34 14 nil 20576 34 2 8 1140850695 65 21856 nil 816 nil 5 nil nil nil 21856 nil 8 1962759008 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 247 255 255 255 4 1 0 0 54 2 0 0 118 1 0 0 ] 193 21888 8 '' 21856 3 8 #() 1154 193 193 nil 27 1186 1232 -17 2000 19 1264 521 1280 229 410 ##( Smalltalk.CheckBox ) 34 16 nil 20576 34 2 8 1140924451 1 22128 4370 nil nil 4416 true nil nil 5 nil nil nil 22128 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 40 0 0 0 124 0 0 0 224 0 0 0 153 0 0 0 ] 193 22160 8 'Remove class meta-&information' 22128 3 8 #() 1154 193 193 nil 27 1186 1232 81 1248 401 1264 249 1280 59 410 ##( Smalltalk.StaticText ) 34 16 nil 20576 34 2 8 1140850944 1 22432 nil nil nil 5 nil nil nil 22432 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 16 0 0 0 73 0 0 0 24 2 0 0 123 0 0 0 ] 193 22464 nil 22432 962 #text: 34 1 8 'Class category information is automatically removed from the image. You can also choose to remove some other meta information that is not normally required by a runtime application. You can also choose which items of meta-information are removed.' 22432 3 8 #() 1154 193 193 nil 27 1186 1232 33 2000 -41 1264 147 1280 101 410 ##( Smalltalk.CheckBox ) 34 16 nil 20576 34 2 8 1140924451 1 22752 4370 nil nil 4416 false nil nil 5 nil nil nil 22752 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 40 0 0 0 62 1 0 0 224 0 0 0 86 1 0 0 ] 193 22784 8 'Compile E&xternal Structures' 22752 3 8 #() 1154 193 193 nil 27 1186 1232 81 1248 401 1264 637 1280 49 410 ##( Smalltalk.CheckBox ) 34 16 nil 20576 34 2 8 1140924451 1 23056 4370 nil nil 4416 false nil nil 5 nil nil nil 23056 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 40 0 0 0 229 0 0 0 224 0 0 0 249 0 0 0 ] 193 23088 8 'Remove class &GUIDs' 23056 3 8 #() 1154 193 193 nil 27 1186 1232 81 1248 401 1264 459 1280 41 410 ##( Smalltalk.CheckBox ) 34 16 nil 20576 34 2 8 1140924451 1 23360 4370 nil nil 4416 false nil nil 5 nil nil nil 23360 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 40 0 0 0 194 0 0 0 224 0 0 0 228 0 0 0 ] 193 23392 8 'Retain instance &variable names' 23360 3 8 #() 1154 193 193 nil 27 1186 1232 81 1248 401 1264 389 1280 69 410 ##( Smalltalk.StaticText ) 34 16 nil 20576 34 2 8 1140850944 1 23664 nil nil nil 5 nil nil nil 23664 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 16 0 0 0 158 0 0 0 24 2 0 0 193 0 0 0 ] 193 23696 nil 23664 962 #text: 34 1 8 'You can choose which items of meta-information are removed. In general, you should retain the recommended default settings.' 23664 3 8 #() 1154 193 193 nil 27 1186 1232 33 2000 -41 1264 317 1280 71 410 ##( Smalltalk.StaticText ) 34 16 nil 20576 34 2 8 1140850944 1 23984 nil nil nil 5 nil nil nil 23984 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 16 0 0 0 17 1 0 0 19 2 0 0 62 1 0 0 ] 193 24016 nil 23984 962 #text: 34 1 8 'The ExternalStructure templates (defined by their #defineFields methods) can be removed by compiling the structure definitions. This saves space but means that published aspects are not available at runtime.' 23984 3 8 #() 1154 193 193 nil 27 1186 1232 33 2000 -51 1264 547 1280 91 170 192 34 8 22752 8 'compileExternalStructures' 23056 8 'stripClassGuids' 23360 8 'retainInstVarNames' 22128 8 'stripClassInfo' nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 103 1 0 0 ] 193 20608 8 'Step 5' 20576 1 34 9 20688 22432 22128 23664 23360 23056 23984 22752 21856 1154 193 193 nil 27 3458 13 410 ##( Smalltalk.ContainerView ) 34 15 nil 3328 34 2 8 1140850688 131073 24592 nil nil nil 5 nil nil nil 24592 674 170 176 34 14 410 ##( Smalltalk.ContainerView ) 34 15 nil 24592 34 2 8 1140850688 131073 24704 nil 816 nil 5 nil nil nil 24704 578 19 1 nil nil 410 ##( Smalltalk.ImageView ) 34 21 nil 24704 34 2 8 1140850944 1 24784 4370 nil false 7330 7362 #= 8 #() 7362 #hash 7424 7442 nil true 7474 nil 8 'Resources\LagoonLogo.bmp' 7536 7552 nil 5 nil nil nil 24784 nil 8 4294902547 3682 nil nil nil 24928 #scale 1 nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 245 1 0 0 5 0 0 0 40 2 0 0 55 0 0 0 ] 193 24816 nil 24784 962 #text: 34 1 8 'Graphic' 24784 3 8 #() 1154 193 193 nil 27 nil 410 ##( Smalltalk.RichTextEdit ) 34 18 nil 24704 34 2 8 1140855108 1 25216 nil 816 nil 5 nil nil nil 25216 nil 8 1463894896 3682 nil nil 41 nil 7906 8 #[ 0 0 0 0 0 0 0 0 160 0 185 4 0 0 0 0 0 0 0 0 ] 898 138 144 34 4 962 #createWindow: 34 1 1010 1042 8 #[ 15 0 0 0 5 0 0 0 236 1 0 0 55 0 0 0 ] 193 25248 nil 25216 962 #text: 34 1 8114 8 '{\urtf1\ansi\ansicpg1252\deff0\deflang2057{\fonttbl{\f0\fswiss\fprq2\fcharset0 Segoe UI;}}
\viewkind4\uc1\pard\f0\fs16 Final Step:\par
\par
Deployment\par
\par
\par
\par
}
' 25216 962 #textLimit: 8 #( 1073741823 ) 25216 962 #resetCharFormat 8208 25216 3 8 #() 1154 193 193 nil 27 170 192 8272 3090 1154 31 11 1154 11 11 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 60 0 0 0 ] 193 24736 8 'Heading' 24704 3 34 2 25216 24784 1154 193 193 nil 27 1186 1232 1 2000 1 1264 1 1280 121 410 ##( Smalltalk.StaticText ) 34 16 nil 24592 34 2 8 1140850944 1 25872 nil nil nil 5 nil nil nil 25872 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 16 0 0 0 173 0 0 0 14 2 0 0 236 0 0 0 ] 193 25904 nil 25872 962 #text: 34 1 8 'Your development image will first be saved in its current state. 

The deployment process that follows may take a minute or two depending on the options selected. At the end of the process there will be a short pause before a prompt confirms that deployment is complete.' 25872 3 8 #() 1154 193 193 nil 27 1186 1232 33 2000 -61 1264 341 1280 153 410 ##( Smalltalk.StaticText ) 34 16 nil 24592 34 2 8 1140850944 1 26192 nil nil nil 5 nil nil nil 26192 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 40 0 0 0 129 0 0 0 134 0 0 0 153 0 0 0 ] 193 26224 nil 26192 962 #text: 34 1 8 '&Image file name:' 26192 3 8 #() 1154 193 193 nil 27 1186 1232 81 1248 189 1264 259 1280 49 410 ##( Smalltalk.StaticText ) 34 16 nil 24592 34 2 8 1140850944 1 26512 nil nil nil 5 nil 498 nil true 530 8 #[ 245 255 255 255 0 0 0 0 0 0 0 0 0 0 0 0 188 2 0 0 0 0 0 0 3 2 1 34 83 0 101 0 103 0 111 0 101 0 32 0 85 0 73 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 ] 193 nil nil 26512 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 16 0 0 0 250 0 0 0 14 2 0 0 44 1 0 0 ] 193 26544 nil 26512 962 #text: 34 1 8 'It is very important that, should the deployment operation fail for whatever reason, you do not save the partially stripped image. If it does fail, you can find diagnostic information in the normal Dolphin error log and/or the deployment log.' 26512 3 8 #() 1154 193 193 nil 27 1186 1232 33 2000 -61 1264 501 1280 101 410 ##( Smalltalk.StaticText ) 34 16 nil 24592 34 2 8 1140850955 262145 26880 nil nil nil 5 nil nil nil 26880 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 140 0 0 0 129 0 0 0 252 1 0 0 149 0 0 0 ] 193 26912 nil 26880 962 #text: 34 1 8 '' 26880 3 8 #() 1154 193 193 nil 27 1186 1232 281 2000 -97 1264 259 1280 41 410 ##( Smalltalk.StaticText ) 34 16 nil 24592 34 2 8 1140850944 1 27200 nil nil nil 5 nil nil nil 27200 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 16 0 0 0 57 1 0 0 14 2 0 0 87 1 0 0 ] 193 27232 nil 27200 962 #text: 34 1 8 'Alternatively you can save your current ImageStripper configuration for later deployment by clicking ''Save Configuration'' now.' 27200 3 8 #() 1154 193 193 nil 27 1186 1232 33 2000 -61 1264 627 1280 61 410 ##( Smalltalk.StaticText ) 34 16 nil 24592 34 2 8 1140850944 1 27520 nil nil nil 5 nil nil nil 27520 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 16 0 0 0 78 0 0 0 14 2 0 0 118 0 0 0 ] 193 27552 nil 27520 962 #text: 34 1 8 'You can choose to deploy this image to a stripped image file now according to the deployment options you have chosen. To do this click ''Deploy''.
' 27520 3 8 #() 1154 193 193 nil 27 1186 1232 33 2000 -61 1264 157 1280 81 170 192 34 2 26880 8 'imageFilePath2' nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 103 1 0 0 ] 193 24624 8 'Final step' 24592 1 34 7 24704 27520 26192 26880 26512 25872 27200 1154 193 193 nil 27 3458 15 410 ##( Smalltalk.ContainerView ) 34 15 nil 3328 34 2 8 1140850688 131073 28080 nil 816 nil 7 nil nil nil 28080 674 170 176 34 8 410 ##( Smalltalk.TextEdit ) 34 16 nil 28080 34 2 8 1140850816 262145 28192 nil 802 #whiteSmoke nil 7 nil nil nil 28192 nil 8 1962751712 3682 nil nil 35 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 210 0 0 0 245 0 0 0 20 2 0 0 9 1 0 0 ] 193 28224 nil 28192 962 #setMarginWidths: 34 1 8 #( 3 3 ) 28192 3 8 #() 1154 193 193 nil 27 1186 1232 421 2000 -49 13088 3 1280 41 410 ##( Smalltalk.RichTextEdit ) 34 18 nil 28080 34 2 8 1140855110 1 28528 nil 816 nil 7 265030 4 ##( Smalltalk.Menu ) nil true 34 10 984134 2 ##( Smalltalk.CommandMenuItem ) 1 850 #chooseSelectionFont 8 '&Font...' 1 1 nil nil nil 983366 1 ##( Smalltalk.DividerMenuItem ) 4097 28642 1 850 #bePlain 8 '&Plain' 1 1 nil nil nil 28642 1 850 #toggleBold 8 '&Bold' 1 1 nil nil nil 28642 1 850 #toggleItalic 8 '&Italic' 1 1 nil nil nil 28642 1 850 #toggleUnderlined 8 '&Underlined' 1 1 nil nil nil 28706 4097 28594 nil true 34 3 28642 1 850 #alignParagraphLeft 8 '&Left' 1 1 nil nil nil 28642 1 850 #alignParagraphCenter 8 '&Centre' 1 1 nil nil nil 28642 1 850 #alignParagraphRight 8 '&Right' 1 1 nil nil nil 8 '&Align' nil 1 nil nil nil nil nil 28706 4097 28642 1 850 #chooseSelectionColor 8 '&Colour...' 1 1 nil nil nil 8 '' nil 1 nil nil nil nil nil nil nil 28528 nil 8 1463894896 3682 nil nil 43 nil 7906 8 #[ 0 0 0 0 0 0 0 0 160 0 185 4 0 0 0 0 0 0 0 0 ] 898 138 144 34 5 962 #createWindow: 34 1 1010 1042 8 #[ 209 0 0 0 84 1 0 0 227 1 0 0 108 1 0 0 ] 193 28560 nil 28528 962 #contextMenu: 34 1 28608 28528 962 #text: 34 1 8114 8 '{\urtf1\ansi\ansicpg1252\deff0\deflang2057{\fonttbl{\f0\fswiss\fprq2\fcharset0 Segoe UI;}}
\viewkind4\uc1\pard\f0\fs16 Otherwise click Next to continue.\par
\par
\par
\pard\qc\par
}
' 28528 962 #textLimit: 8 #( 1073741823 ) 28528 962 #resetCharFormat 8208 28528 3 8 #() 1154 193 193 nil 27 1186 1232 419 1248 549 1264 681 1280 49 410 ##( Smalltalk.ImageView ) 34 21 nil 28080 34 2 8 1140850944 1 29600 4370 nil false 7330 7362 #= 8 #() 7362 #hash 7424 7442 nil true 7474 nil 8 'Resources\LagoonSideBar.jpg' 7536 816 nil 7 nil nil nil 29600 nil 8 4294902547 3682 nil nil nil 29744 #scaleToFit 1 nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 189 0 0 0 114 1 0 0 ] 193 29632 nil 29600 962 #text: 34 1 8 'Lagoon Graphic' 29600 3 8 #() 1154 193 193 nil 27 1186 1232 1 1248 379 1264 1 1280 741 410 ##( Smalltalk.RichTextEdit ) 34 18 nil 28080 34 2 8 1140855110 1 30048 nil 816 nil 7 28594 nil true 34 10 28642 1 850 #chooseSelectionFont 8 '&Font...' 1 1 nil nil nil 28706 4097 28642 1 850 #bePlain 8 '&Plain' 1 1 nil nil nil 28642 1 850 #toggleBold 8 '&Bold' 1 1 nil nil nil 28642 1 850 #toggleItalic 8 '&Italic' 1 1 nil nil nil 28642 1 850 #toggleUnderlined 8 '&Underlined' 1 1 nil nil nil 28706 4097 28594 nil true 34 3 28642 1 850 #alignParagraphLeft 8 '&Left' 1 1 nil nil nil 28642 1 850 #alignParagraphCenter 8 '&Centre' 1 1 nil nil nil 28642 1 850 #alignParagraphRight 8 '&Right' 1 1 nil nil nil 8 '&Align' nil 1 nil nil nil nil nil 28706 4097 28642 1 850 #chooseSelectionColor 8 '&Colour...' 1 1 nil nil nil 8 '' nil 1 nil nil nil nil nil nil nil 30048 nil 8 1463894896 3682 nil nil 43 nil 7906 8 #[ 0 0 0 0 0 0 0 0 160 0 185 4 0 0 0 0 0 0 0 0 ] 898 138 144 34 5 962 #createWindow: 34 1 1010 1042 8 #[ 209 0 0 0 0 0 0 0 21 2 0 0 244 0 0 0 ] 193 30080 nil 30048 962 #contextMenu: 34 1 30112 30048 962 #text: 34 1 8114 8 '{\urtf1\ansi\ansicpg1252\deff0\deflang2057{\fonttbl{\f0\fswiss\fprq2\fcharset0 Segoe UI;}}
\viewkind4\uc1\pard\f0\fs16\par
Welcome to the Dolphin Lagoon Application Deployment Wizard\par
\par
This wizard helps you configure an ImageStripper that can be used to strip unnecessary objects from your Dolphin image and to save it to an image file that holds only your application. Dolphin.exe runs the application when it is given the name of that file. \par
\par
\par
\par
\par
If the ImageStripper attached to this wizard has already been configured then you may immediately deploy this image to the image file below by clicking the Deploy button.\par
\par
}
' 30048 962 #textLimit: 8 #( 1073741823 ) 30048 962 #resetCharFormat 8208 30048 3 8 #() 1154 193 193 nil 27 1186 1232 419 2000 -47 1264 1 1280 489 170 192 34 2 28192 8 'imageFilePath1' nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 103 1 0 0 ] 193 28112 8 'Intro' 28080 3 34 4 29600 30048 28192 28528 1154 193 193 nil 27 3458 17 410 ##( Smalltalk.ContainerView ) 34 15 nil 3328 34 2 8 1140850688 131073 31312 nil nil nil 5 nil nil nil 31312 674 170 176 34 8 410 ##( Smalltalk.StaticText ) 34 16 nil 31312 34 2 8 1140850944 1 31424 nil nil nil 5 nil nil nil 31424 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 40 0 0 0 200 0 0 0 164 0 0 0 4 1 0 0 ] 193 31456 nil 31424 962 #text: 34 1 8 'Choose a the class of &ImageStripper to install.' 31424 3 8 #() 1154 193 193 nil 27 1186 1232 81 1248 249 1264 401 1280 121 410 ##( Smalltalk.StaticText ) 34 16 nil 31312 34 2 8 1140850944 1 31744 nil nil nil 5 nil nil nil 31744 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 14 0 0 0 114 0 0 0 247 1 0 0 188 0 0 0 ] 193 31776 nil 31744 962 #text: 34 1 8 'The ImageStripper determines how your image will be stripped of unnecessary objects. Under most circumstances the standard ImageStripper class is sufficient, but it is possible to write your own customized stripper if required.' 31744 3 8 #() 1154 193 193 nil 27 1186 1232 29 2000 -107 1264 229 1280 149 410 ##( Smalltalk.ComboBox ) 34 17 nil 31312 34 2 8 1144063491 1025 32064 8594 138 144 8272 nil 8656 816 nil 5 nil nil nil 32064 nil 8 1962368288 ##( Smalltalk.BasicListAbstract ) 8688 401 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 174 0 0 0 204 0 0 0 241 1 0 0 171 1 0 0 ] 193 32096 8 '' 32064 3 8 #() 1154 193 193 nil 27 1186 1232 349 2000 -119 1264 409 1280 41 410 ##( Smalltalk.ContainerView ) 34 15 nil 31312 34 2 8 1140850688 131073 32368 nil 816 nil 5 nil nil nil 32368 578 19 1 nil nil 410 ##( Smalltalk.ImageView ) 34 21 nil 32368 34 2 8 1140850944 1 32448 4370 nil false 7330 7362 #= 8 #() 7362 #hash 7424 7442 nil true 7474 nil 8 'Resources\LagoonLogo.bmp' 7536 7552 nil 5 nil nil nil 32448 nil 8 4294902547 3682 nil nil nil 32592 #scale 1 nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 245 1 0 0 5 0 0 0 40 2 0 0 55 0 0 0 ] 193 32480 nil 32448 962 #text: 34 1 8 'Graphic' 32448 3 8 #() 1154 193 193 nil 27 nil 410 ##( Smalltalk.RichTextEdit ) 34 18 nil 32368 34 2 8 1140855108 1 32880 nil 816 nil 5 nil nil nil 32880 nil 8 1463894896 3682 nil nil 41 nil 7906 8 #[ 0 0 0 0 0 0 0 0 160 0 185 4 0 0 0 0 0 0 0 0 ] 898 138 144 34 4 962 #createWindow: 34 1 1010 1042 8 #[ 15 0 0 0 5 0 0 0 236 1 0 0 55 0 0 0 ] 193 32912 nil 32880 962 #text: 34 1 8114 8 '{\urtf1\ansi\ansicpg1252\deff0\deflang2057{\fonttbl{\f0\fswiss\fprq2\fcharset0 Segoe UI;}}
\viewkind4\uc1\pard\f0\fs16 Step 1:\par
\par
Choose an ImageStripper to perform the deployment process\par
\par
\par
\par
}
' 32880 962 #textLimit: 8 #( 1073741823 ) 32880 962 #resetCharFormat 8208 32880 3 8 #() 1154 193 193 nil 27 170 192 8272 3090 1154 31 11 1154 11 11 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 60 0 0 0 ] 193 32400 8 'Heading' 32368 3 34 2 32880 32448 1154 193 193 nil 27 1186 1232 1 2000 1 1264 1 1280 121 170 192 34 2 32064 8 'imageStripperClass' nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 103 1 0 0 ] 193 31344 8 'Step 1' 31312 1 34 4 32368 31744 31424 32064 1154 193 193 nil 27 3458 19 410 ##( Smalltalk.ContainerView ) 34 15 nil 3328 34 2 8 1140850688 131073 33776 nil nil nil 5 nil nil nil 33776 674 170 176 34 14 410 ##( Smalltalk.CheckBox ) 34 16 nil 33776 34 2 8 1140924451 1 33888 4370 nil nil 4416 false nil nil 5 nil nil nil 33888 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 40 0 0 0 104 0 0 0 224 0 0 0 124 0 0 0 ] 193 33920 8 'Remove &Class Builder' 33888 3 8 #() 1154 193 193 nil 27 1186 1232 81 1248 401 1264 209 1280 41 410 ##( Smalltalk.CheckBox ) 34 16 nil 33776 34 2 8 1140924451 1 34192 4370 nil nil 4416 true nil nil 5 nil nil nil 34192 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 35 0 0 0 225 0 0 0 224 0 0 0 249 0 0 0 ] 193 34224 8 'Fold duplicate s&trings' 34192 3 8 #() 1154 193 193 nil 27 1186 1232 71 1248 379 1264 451 1280 49 410 ##( Smalltalk.StaticText ) 34 16 nil 33776 34 2 8 1140850944 1 34496 nil nil nil 5 nil nil nil 34496 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 15 0 0 0 195 0 0 0 242 1 0 0 219 0 0 0 ] 193 34528 nil 34496 962 #text: 34 1 8 'Duplicate instances of some read-only objects can be folded to a single objects.' 34496 3 8 #() 1154 193 193 nil 27 1186 1232 31 2000 -117 1264 391 1280 49 410 ##( Smalltalk.StaticText ) 34 16 nil 33776 34 2 8 1140850944 1 34816 nil nil nil 5 nil nil nil 34816 nil 8 1962964032 3682 nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 14 0 0 0 80 0 0 0 252 1 0 0 104 0 0 0 ] 193 34848 nil 34816 962 #text: 34 1 8 'If you don''t need to create new classes at runtime the ClassBuilder can be removed.' 34816 3 8 #() 1154 193 193 nil 27 1186 1232 29 2000 -97 1264 161 1280 49 410 ##( Smalltalk.ContainerView ) 34 15 nil 33776 34 2 8 1140850688 131073 35136 nil 816 nil 5 nil nil nil 35136 578 19 1 nil nil 410 ##( Smalltalk.ImageView ) 34 21 nil 35136 34 2 8 1140850944 1 35216 4370 nil false 7330 7362 #= 8 #() 7362 #hash 7424 7442 nil true 7474 nil 8 'Resources\LagoonLogo.bmp' 7536 7552 nil 5 nil nil nil 35216 nil 8 4294902547 3682 nil nil nil 35360 #scale 1 nil nil 898 138 144 34 2 962 #createWindow: 34 1 1010 1042 8 #[ 245 1 0 0 5 0 0 0 40 2 0 0 55 0 0 0 ] 193 35248 nil 35216 962 #text: 34 1 8 'Graphic' 35216 3 8 #() 1154 193 193 nil 27 nil 410 ##( Smalltalk.RichTextEdit ) 34 18 nil 35136 34 2 8 1140855108 1 35648 nil 816 nil 5 nil nil nil 35648 nil 8 1463894896 3682 nil nil 41 nil 7906 8 #[ 0 0 0 0 0 0 0 0 160 0 185 4 0 0 0 0 0 0 0 0 ] 898 138 144 34 4 962 #createWindow: 34 1 1010 1042 8 #[ 15 0 0 0 5 0 0 0 236 1 0 0 55 0 0 0 ] 193 35680 nil 35648 962 #text: 34 1 8114 8 '{\urtf1\ansi\ansicpg1252\deff0\deflang2057{\fonttbl{\f0\fswiss\fprq2\fcharset0 Segoe UI;}}
\viewkind4\uc1\pard\f0\fs16 Step 6:\par
\par
Miscellaneous stripping options\par
\par
\par
\par
}
' 35648 962 #textLimit: 8 #( 1073741823 ) 35648 962 #resetCharFormat 8208 35648 3 8 #() 1154 193 193 nil 27 170 192 8272 3090 1154 31 11 1154 11 11 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 60 0 0 0 ] 193 35168 8 'Heading' 35136 3 34 2 35648 35216 1154 193 193 nil 27 1186 1232 1 2000 1 1264 1 1280 121 410 ##( Smalltalk.GroupBox ) 34 14 nil 33776 34 2 8 1140850695 65 36304 nil 816 nil 5 nil nil nil 36304 nil 8 1962759008 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 163 0 0 0 45 2 0 0 103 1 0 0 ] 193 36336 8 '' 36304 3 8 #() 1154 193 193 nil 27 1186 1232 1 2000 1 1264 327 1280 393 410 ##( Smalltalk.CheckBox ) 34 16 nil 33776 34 2 8 1140924451 1 36576 4370 nil nil 4416 true nil nil 5 nil nil nil 36576 nil 8 1962759008 3682 nil nil nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 35 0 0 0 255 0 0 0 224 0 0 0 19 1 0 0 ] 193 36608 8 'Fold duplicate b&ytecode arrays' 36576 3 8 #() 1154 193 193 nil 27 1186 1232 71 1248 379 1264 511 1280 41 170 192 34 6 33888 8 'stripClassBuilder' 36576 8 'stripDuplicateBytecodes' 34192 8 'stripDuplicateStrings' nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 45 2 0 0 103 1 0 0 ] 193 33808 8 'Step 6' 33776 1 34 7 35136 34816 33888 34496 34192 36576 36304 1154 193 193 nil 27 28080 nil nil nil 170 192 34 2 28080 8 'Intro' nil 898 138 144 34 1 962 #createWindow: 34 1 1010 1042 8 #[ 0 0 0 0 0 0 0 0 47 2 0 0 105 1 0 0 ] 193 3360 8 '' 3328 3 34 9 28080 31312 3488 9216 12336 20576 33776 17344 24592 1154 193 193 nil 27 170 192 34 2 3328 8 'Steps' nil nil nil nil nil 3 nil nil 1154 2049 881 1154 1151 881 1 nil 193 590598 ##( Smalltalk.Semaphore ) nil nil 1 false 8 2005832576 nil nil nil nil 898 138 144 34 2 962 #createWindow: 34 1 786950 ##( Smalltalk.CreateDialog ) 3090 1154 10751 21 1154 11901 901 193 416 962 #setWindowText: 34 1 8 'Lagoon Deployment Wizard' 416 1 34 2 3328 608 1154 193 193 nil 29 )!

saveImageOnDeploy
	"Answer whether the image will be saved before image stripping commences when initiated
	by instances of the receiver."

	^SaveImageOnDeploy!

saveImageOnDeploy: aBoolean
	"Set whether the image will be saved before image stripping commences when initiated
	by instances of the receiver."

	SaveImageOnDeploy := aBoolean!

toolsFolderIcon
	"Answer an instance of SmalltalkSystemIcon suitable for representing the
	receiver in the system folder."

	^SmalltalkSystemIcon showModal: self description: self displayString! !

!ApplicationDeploymentWizard class categoriesForMethods!
defaultAdditionalAccelerators!constants!private! !
defaultModel!models!public! !
displayOn:!displaying!public! !
icon!constants!public! !
initialize!initializing!private! !
publishedAspects!development!public! !
resource_Default_view!public!resources-views! !
saveImageOnDeploy!options!public! !
saveImageOnDeploy:!options!public! !
toolsFolderIcon!accessing!public! !
!

