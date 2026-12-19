"Filed out from Dolphin Smalltalk"!

Dialog subclass: #DolphinAboutBox
	instanceVariableNames: 'logoPresenter versionPresenter copyrightPresenter'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

DolphinAboutBox guid: ( GUID fromString: '{375af81a-3c0c-48f0-89b9-4d4403887601}' )!

DolphinAboutBox comment: 'DolphinAboutBox is the About box of the development system. It shows the
logo, the version, the copyright notices of the VM, one line for each
holder, and the licence. Its subject is the <VersionInfo> of the VM, which it leaves unchanged.

The logo is read from Resources\DolphinLogo.png in the installation folder
and scaled with GDI+ to fit its view. Without that file the dialog shows no
logo.

Instance Variables:
	logoPresenter		<ImagePresenter> holding the scaled logo.
	versionPresenter		<TextPresenter> holding the version.
	copyrightPresenter	<TextPresenter> holding the copyright notices and the licence.'!

!DolphinAboutBox categoriesForClass!MVP-Presenters! !

!DolphinAboutBox methodsFor!

copyrightText
	"Private - Answer the copyright notices of the subject, one on each line,
	followed by a blank line and the licence notice."

	| stream |
	stream := String writeStream.
	self subject legalCopyrights do: [ :each | stream nextPutAll: each ]
		separatedBy: [ stream nextPutAll: String lineDelimiter ].
	stream
		nextPutAll: String lineDelimiter;
		nextPutAll: String lineDelimiter;
		nextPutAll: self class licenceNotice.
	^stream contents!

createComponents
	"Create the presenters contained by the receiver."

	super createComponents.
	logoPresenter := self add: ImagePresenter new name: 'logo'.
	versionPresenter := self add: TextPresenter new name: 'version'.
	copyrightPresenter := self add: TextPresenter new name: 'copyright'!

onViewOpened
	"Received when the receiver's view has been connected."

	super onViewOpened.
	versionPresenter value: SessionManager current versionString.
	copyrightPresenter value: self copyrightText.
	self showLogo!

showLogo
	"Private - Show the logo, scaled to fit the logo view, or hide that view if
	there is no logo file."

	| logo |
	self view validateLayout.
	logo := self class logoFitting: logoPresenter view clientExtent.
	logo isNil ifTrue: [ ^logoPresenter view hide ].
	logoPresenter value: logo! !

!DolphinAboutBox categoriesForMethods!
copyrightText!helpers!private! !
createComponents!initializing!public! !
onViewOpened!event handling!public! !
showLogo!helpers!private! !
!

!DolphinAboutBox class methodsFor!

defaultModel
	"Answer the version information of the VM, which the About box shows."

	^VMLibrary default versionInfo!

icon
	"Answers an Icon that can be used to represent this class."

	^SessionManager current icon!

licenceNotice
	"Answer the line that says under which licence Dolphin may be used."

	^'Dolphin Smalltalk is open source software. You may use, copy, modify and distribute it under the terms of the MIT licence.'!

logoFilename
	"Answer the path of the logo, relative to the installation folder."

	^'Resources\DolphinLogo.png'!

logoFitting: aPoint
	"Answer a <Bitmap> of the logo, scaled with high quality to fit within the
	extent aPoint in pixels, keeping its aspect ratio. Answer nil if there is no
	logo file."

	| path source scale scaled bitmap |
	path := FileLocator installRelative localFileSpecFor: self logoFilename.
	( File exists: path ) ifFalse: [ ^nil ].
	source := GdiplusBitmap fromFile: path usingLocator: nil.
	scale := ( aPoint x / source width ) min: aPoint y / source height.
	scaled := GdiplusBitmap fromImage: source extent: ( source extent * scale ) rounded.
	bitmap := scaled asBitmap.
	scaled free.
	source free.
	^bitmap!

resource_Default_view
	"Answer the literal data from which the 'Default view' resource can be reconstituted.
	DO NOT EDIT OR RECATEGORIZE THIS METHOD.

	If you wish to modify this resource evaluate:
	ViewComposer openOn: (ResourceIdentifier class: self selector: #resource_Default_view)
	"

	^#( #'!!STL' 4 788558 11 ##( Smalltalk.STBViewProxy ) ##( Smalltalk.DialogView ) 34 34 nil nil 8 #( 13107200 65536 ) 416 nil 655878 ##( Smalltalk.ThemeColor ) #dialog nil 133 nil nil nil 416 788230 ##( Smalltalk.BorderLayout ) 1 1 nil 410 ##( Smalltalk.ContainerView ) 34 15 nil 416 34 2 8 1140850688 131073 528 nil nil nil 5 nil nil nil 528 498 1 1 410 ##( Smalltalk.StaticText ) 34 16 nil 528 34 2 8 1140850945 1 608 721990 2 ##( Smalltalk.ValueHolder ) nil false 1310726 ##( Smalltalk.EqualitySearchPolicy ) nil nil nil 5 nil nil nil 608 nil 8 140721451567376 852486 ##( Smalltalk.NullConverter ) nil nil nil 983302 ##( Smalltalk.MessageSequence ) 138 144 34 2 721670 ##( Smalltalk.MessageSend ) #createWindow: 34 1 787462 ##( Smalltalk.CreateWindow ) 262406 ##( Smalltalk.RECT ) 8 #[ 0 0 0 0 0 0 0 0 84 1 0 0 28 0 0 0 ] 193 640 nil 608 850 #text: 34 1 8 '' 608 3 8 #() 328198 ##( Smalltalk.Point ) 193 193 nil 27 410 ##( Smalltalk.ContainerView ) 34 15 nil 528 34 2 8 1140850688 131073 1072 nil nil nil 5 nil nil nil 1072 656198 1 ##( Smalltalk.FlowLayout ) 1 1 11 170 192 8 #() nil 786 138 144 34 1 850 #createWindow: 34 1 898 930 8 #[ 0 0 0 0 130 0 0 0 84 1 0 0 170 0 0 0 ] 193 1104 8 '' 1072 3 34 1 410 ##( Smalltalk.PushButton ) 34 20 nil 1072 34 2 8 1140924416 1 1360 nil 327686 ##( Smalltalk.Color ) #default nil 5 nil nil nil 1360 nil 8 140721452426048 1180998 4 ##( Smalltalk.CommandDescription ) #ok 8 'OK' 1 1 nil nil true nil nil nil 786 138 144 34 1 850 #createWindow: 34 1 898 930 8 #[ 125 0 0 0 0 0 0 0 215 0 0 0 28 0 0 0 ] 193 1392 8 'OK' 1360 3 8 #() 1042 193 193 nil 29 1042 193 193 nil 27 nil nil 410 ##( Smalltalk.StaticText ) 34 16 nil 528 34 2 8 1140850945 1 1712 674 nil false 720 nil nil nil 5 nil nil nil 1712 nil 8 140721451567376 754 nil nil nil 786 138 144 34 2 850 #createWindow: 34 1 898 930 8 #[ 0 0 0 0 28 0 0 0 84 1 0 0 130 0 0 0 ] 193 1744 nil 1712 850 #text: 34 1 8 '' 1712 3 8 #() 1042 193 193 nil 27 170 192 34 4 608 8 'version' 1712 8 'copyright' nil 786 138 144 34 1 850 #createWindow: 34 1 898 930 8 #[ 12 0 0 0 109 1 0 0 96 1 0 0 23 2 0 0 ] 193 560 8 '' 528 3 34 3 608 1712 1072 1042 193 193 nil 27 nil nil 410 ##( Smalltalk.ImageView ) 34 21 nil 416 34 2 8 1140850944 1 2272 674 nil false 720 nil 1440 nil 5 nil nil nil 2272 nil nil 754 nil nil nil nil #centered nil nil nil 786 138 144 34 2 850 #createWindow: 34 1 898 930 8 #[ 12 0 0 0 12 0 0 0 96 1 0 0 109 1 0 0 ] 193 2304 nil 2272 850 #text: 34 1 8 '' 2272 3 8 #() 1042 193 193 nil 27 170 192 34 2 2272 8 'logo' 590342 ##( Smalltalk.Rectangle ) 1042 25 25 1042 25 13 nil nil nil nil 8241 nil nil nil nil 1 nil 193 590598 ##( Smalltalk.Semaphore ) nil nil 1 nil 8 140721986298208 nil nil nil nil 786 138 144 34 2 850 #createWindow: 34 1 786950 ##( Smalltalk.CreateDialog ) 2626 1042 1 1 1042 761 1161 193 416 850 #setWindowText: 34 1 8 'About Dolphin Smalltalk' 416 1 34 2 2272 528 1042 193 193 nil 29 )! !

!DolphinAboutBox class categoriesForMethods!
defaultModel!models!public! !
icon!constants!public! !
licenceNotice!constants!public! !
logoFilename!constants!public! !
logoFitting:!helpers!public! !
resource_Default_view!public!resources-views! !
!

