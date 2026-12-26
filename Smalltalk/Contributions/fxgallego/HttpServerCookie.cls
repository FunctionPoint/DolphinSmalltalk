"Filed out from Dolphin Smalltalk"!

HttpServerObject subclass: #HttpServerCookie
	instanceVariableNames: 'name value domain path expires maxAge secure httpOnly'
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

HttpServerCookie guid: ( GUID fromString: '{eeb1f591-82ef-4f5f-920b-8f3fca6a1d76}' )!

HttpServerCookie comment: 'This cookie object conforms to the RFC 6265, section 4.1: Set-Cookie "HTTP State Management Mechanism".
The specification has PROPOSED STANDARD status (JAN-2018)'!

!HttpServerCookie categoriesForClass!Unclassified! !

!HttpServerCookie methodsFor!

asString
	^self printString!

domain
	^domain!

domain: anObject
	domain := anObject!

expires
	^expires!

expires: anObject
	expires := anObject!

expiresLocalTime: aTimeStamp
	"TimeStamp doesn't handles TZ info and the receiver uses GMT
	so this helps correctly set the expire data."

	| bias |
	"GMT = local time + bias. bias are minutes"
	bias := Locale default timeZoneInformation last bias * 60.
	self expires: ( aTimeStamp addSeconds: bias )!

httpOnly
	^httpOnly!

httpOnly: anObject
	httpOnly := anObject!

initialize
	super initialize.
	httpOnly := secure := false
	!

maxAge
	^maxAge!

maxAge: anObject
	maxAge := anObject!

name
	^name!

name: anObject
	name := anObject!

path
	^path!

path: anObject
	path := anObject!

printOn: target
	target
		nextPutAll: self name;
		nextPut: $=;
		nextPutAll: self value.
	self expires
		ifNotNil: 
			[ target nextPutAll: '; Expires='.
			self printRFC1123: self expires asTimeStamp on: target ].
	self maxAge
		ifNotNil: 
			[ target
				nextPutAll: '; Max-Age=';
				nextPutAll: self maxAge displayString ].
	self domain
		ifNotNil: 
			[ target
				nextPutAll: '; Domain=';
				nextPutAll: self domain displayString ].
	self path
		ifNotNil: 
			[ target
				nextPutAll: '; Path=';
				nextPutAll: self path displayString ].
	self secure ifTrue: [ target nextPutAll: '; Secure' ].
	self httpOnly ifTrue: [ target nextPutAll: '; HttpOnly' ]!

printRFC1123: aTimeStamp on: aStream
	| lcEnglishUS |
	lcEnglishUS := Locale lcid: 1033.
	aStream
		nextPutAll: ( lcEnglishUS dayOfWeekAbbreviation: aTimeStamp date dayOfWeek );
		nextPutAll: ', '.
	lcEnglishUS
		printDate: aTimeStamp date
		on: aStream
		format: 'dd MMM yyyy'.
	aStream space.
	aTimeStamp time printOn: aStream format: 'HH:mm:ss'.
	aStream nextPutAll: ' GMT'!

secure
	^secure!

secure: anObject
	secure := anObject!

value
	^value!

value: anObject
	value := anObject! !

!HttpServerCookie categoriesForMethods!
asString!public! !
domain!accessing!public! !
domain:!accessing!public! !
expires!accessing!public! !
expires:!accessing!public! !
expiresLocalTime:!public! !
httpOnly!accessing!public! !
httpOnly:!accessing!public! !
initialize!private! !
maxAge!accessing!public! !
maxAge:!accessing!public! !
name!accessing!public! !
name:!accessing!public! !
path!accessing!public! !
path:!accessing!public! !
printOn:!accessing!public! !
printRFC1123:on:!accessing!private! !
secure!accessing!public! !
secure:!accessing!public! !
value!accessing!public! !
value:!accessing!public! !
!

!HttpServerCookie class methodsFor!

name: nameString value: valueString
	^self basicNew initialize
		name: nameString;
		value: valueString;
		yourself!

new
	self shouldNotImplement! !

!HttpServerCookie class categoriesForMethods!
name:value:!public! !
new!private! !
!

