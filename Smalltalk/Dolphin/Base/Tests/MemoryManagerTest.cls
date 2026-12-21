"Filed out from Dolphin Smalltalk"!

DolphinTest subclass: #MemoryManagerTest
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

MemoryManagerTest guid: ( GUID fromString: '{088afee2-2321-4479-b639-9f5fdc0e4418}' )!

MemoryManagerTest comment: ''!

!MemoryManagerTest categoriesForClass!Unclassified! !

!MemoryManagerTest methodsFor!

isLargeAddressAware
	"Private - Answer whether the VM can use more than 2GB of address space (the flag IMAGE_FILE_LARGE_ADDRESS_AWARE in its PE header)."

	| base |
	base := VMLibrary default handle asInteger asExternalAddress.
	^( base wordAtOffset: ( base dwordAtOffset: 16r3C ) + 22 ) allMask: 16r20!

testBytesUsedByObject
	| meman granularity |
	meman := MemoryManager current.
	granularity := 8.
	self assert: meman objectHeaderSize equals: 0.
	self assert: ( meman bytesUsedByObject: 1 ) equals: 0.
	"Byte object"
	"Zero length object has no body"
	self assert: ( meman bytesUsedByObject: #[] ) equals: 0 + 32.
	self assert: ( meman bytesUsedByObject: #[ 1 ] ) equals: granularity + 32.
	self assert: ( meman bytesUsedByObject: #[ 1 2 ] ) equals: granularity + 32.
	self assert: ( meman bytesUsedByObject: #[ 1 2 3 ] ) equals: granularity + 32.
	self assert: ( meman bytesUsedByObject: ( 1 to: granularity ) asByteArray ) equals: granularity + 32.
	self assert: ( meman bytesUsedByObject: ( 1 to: granularity + 1 ) asByteArray )
		equals: granularity * 2 + 32.

	"Null termianted byte object"
	"Cannot have a zero length string because they are null terminated"
	self assert: ( meman bytesUsedByObject: '' ) equals: granularity + 32.
	self assert: ( meman bytesUsedByObject: '1' ) equals: granularity + 32.
	self assert: ( meman bytesUsedByObject: '12' ) equals: granularity + 32.
	self assert: ( meman bytesUsedByObject: '123' ) equals: granularity + 32.
	self assert: ( meman bytesUsedByObject: '1234' ) equals: granularity + 32.
	"The null terminator takes 2 bytes"
	self assert: ( meman bytesUsedByObject: '123456' ) equals: granularity + 32.
	self assert: ( meman bytesUsedByObject: '1234567' ) equals: granularity * 2 + 32.
	self assert: ( meman bytesUsedByObject: '123' asUtf16String ) equals: granularity + 32.
	self assert: ( meman bytesUsedByObject: '1234' asUtf16String ) equals: granularity * 2 + 32.

	"Pointer object with no inst vars"
	self assert: ( meman bytesUsedByObject: #() ) equals: 0 + 32.
	self assert: ( meman bytesUsedByObject: #( 1 ) ) equals: 8 + 32.
	self assert: ( meman bytesUsedByObject: #( 1 2 ) ) equals: 8 * 2 + 32!

testCollectGarbageDeepChain
	"Collect garbage while a chain of a million objects, each referring to the next, is reachable,
	which used to overflow the VM's stack: marking was recursive. The chain is circular, so that
	only the garbage collector, not reference counting, can free it."

	| first last weak length link |
	first := Association new.
	last := first.
	1000000 timesRepeat: [ last value: ( last := Association new ) ].
	last value: first.
	weak := WeakArray with: first.
	last := nil.
	MemoryManager current collectGarbage.
	"The chain survived, whole"
	length := 1.
	link := first value.
	[ link == first ] whileFalse: 
			[ length := length + 1.
			link := link value ].
	self assert: length equals: 1000001.
	"Once unreachable, it is collected"
	first := link := nil.
	MemoryManager current collectGarbage.
	"(Not assert:identicalTo:, which would print the chain if it failed)"
	self assert: ( weak at: 1 ) == DeadObject current!

testCollectGarbageLargeGraph
	"Collect garbage, and compact, with 200,000 objects that refer to each other at random, half of which
	are garbage. The VM marks so many objects on several threads."

	| size objects random weak |
	size := 200000.
	random := 1.
	objects := ( 1 to: size ) collect: [ :i | Array with: i with: i printString with: nil with: nil ].
	objects do: 
			[ :each |
			"Odd objects refer to odd ones only, and the even ones to any"
			3 to: 4
				do: 
					[ :i |
					random := ( random * 1103 + 12345 ) \\ size.
					each at: i
						put: ( objects at: ( each first odd ifTrue: [ random bitOr: 1 ] ifFalse: [ random + 1 ] ) ) ] ].
	weak := WeakArray withAll: objects.
	2 to: size by: 2 do: [ :i | objects at: i put: nil ].
	MemoryManager current collectGarbage.
	self assert: ( ( 1 to: size ) allSatisfy: 
				[ :i |
				( weak at: i ) == ( i odd ifTrue: [ objects at: i ] ifFalse: [ DeadObject current ] ) ] ).
	MemoryManager current compact.
	self assert: ( ( 1 to: size by: 2 ) allSatisfy: 
				[ :i |
				| each |
				each := objects at: i.
				each first = i and: 
						[ each second = i printString
							and: [ each third first odd and: [ ( objects at: each fourth first ) == each fourth ] ] ] ] )!

testCompactFullObjectTable
	"Compact while every entry of the object table is in use, which used to crash the VM. The table
	grows by 8192 entries at a time, and after a compaction fewer than that are free. A few entries are
	also used for other objects, so try a range of counts in order to fill the table exactly."

	| subject objects |
	subject := MemoryManager current.
	objects := Array new: 8192.
	0 to: 40
		do:
			[ :others |
			| used |
			objects atAllPut: nil.
			subject compact.
			used := subject compact.
			1 to: 8192 - ( used \\ 8192 ) - others do: [ :i | objects at: i put: Object new ].
			subject compact ].
	"The table must still be able to grow"
	1 to: objects size do: [ :i | objects at: i put: ( Array with: i ) ].
	self assert: ( ( 1 to: objects size ) allSatisfy: [ :i | ( objects at: i ) first = i ] )!

testFinalizeReferrerFirst
	"An object that can be reached from another one that is being finalized must not be finalized in the
	same collection, whichever of the two comes first in the object table."

	#( #( #parent #child ) #( #child #parent ) ) do: 
			[ :order |
			| log objects cycle |
			log := OrderedCollection new.
			objects := IdentityDictionary new.
			order do: [ :each | objects at: each put: ( FinalizationRecorder new name: each log: log ) ].
			"Cycles, so that only the garbage collector can find that they are garbage"
			cycle := Array with: ( objects at: #parent ) with: ( objects at: #child ).
			( objects at: #parent ) referent: cycle.
			( objects at: #child ) referent: ( objects at: #child ).
			objects := cycle := nil.
			MemoryManager current
				collectGarbage;
				administerLastRites.
			self assert: log asArray equals: #( #parent ).
			MemoryManager current
				collectGarbage;
				administerLastRites.
			self assert: log asArray equals: #( #parent #child ) ]!

testFreeDeepChain
	"Drop the only reference to a chain of a million objects, each referring to the next, which used
	to overflow the VM's stack: freeing what reference counting drops was recursive. The chain isn't
	circular, so reference counting frees it."

	| first last before |
	before := Association primAllInstances size.
	first := Association new.
	last := first.
	1000000 timesRepeat: [ last value: ( last := Association new ) ].
	last := nil.
	self assert: Association primAllInstances size >= ( before + 1000001 ).
	first := nil.
	MemoryManager current collectGarbage.
	self assert: Association primAllInstances size <= before!

testInstanceStatsBytes
	"The bytes that the VM counts for the instances of a class are those that #bytesUsedByObject: calculates for each of them."

	| subject classes stats |
	subject := MemoryManager current.
	classes := {Utf8String. Utf16String. Float. Class. Metaclass. Semaphore}.
	subject collectGarbage.
	stats := subject instanceStats: classes.
	classes do: 
			[ :each |
			| instances bytes |
			instances := each primAllInstances.
			bytes := instances inject: 0 into: [ :sum :obj | sum + ( subject bytesUsedByObject: obj ) ].
			"The test itself creates a few objects between counting and listing the instances"
			self assert: ( ( stats at: each ) first - instances size ) abs < 10.
			self assert: ( ( stats at: each ) second - bytes ) abs < 1000 ]!

testInstanceStatsOver1GB
	"The number of bytes used by the instances of a class doesn't have to fit in a SmallInteger."

	| arrays stats |
	self skipUnless: [ self isLargeAddressAware ].
	arrays := ( 1 to: 140 ) collect: [ :each | ByteArray new: 16r800000 ].
	stats := MemoryManager current instanceStats: {ByteArray. Object}.
	self assert: ( stats at: ByteArray ) second > ( arrays size * 16r800000 ).
	self assert: ( stats at: ByteArray ) second < ( ( arrays size + 1 ) * 16r800000 ).
	self assert: ( stats at: Object ) second isInteger.
	stats := MemoryManager current primInstanceStats: nil.
	self assert: ( stats at: ( stats indexOf: ByteArray ) + 2 ) > ( arrays size * 16r800000 )!

testMaxObjects
	"An image can't be saved with a higher maximum number of objects than the VM allows."

	| limit fileName |
	limit := 16384 * 65536.
	self assert: MemoryManager current maxObjects equals: limit.
	fileName := File temporaryFilename.
	File delete: fileName.
	self should: [ SessionManager current
				primSnapshot: fileName
				backup: false
				type: 0
				maxObjects: limit + 1 ]
		raise: Error.
	self deny: ( File exists: fileName )!

testObjectTooLarge
	"An object's body can't be larger than 2GB. Asking for more must fail, whatever memory there is, rather than create an object with a wrong size."

	| array |
	{[ Array new: SmallInteger maximum ].
		[ Array new: 16r10000000 ].
		[ Array new: 16r20000000 ].
		[ Array new: 16r20000000 withAll: 0 ].
		[ Utf16String new: SmallInteger maximum ].
		[ Array new: 1 max: SmallInteger maximum ].
		"The number of bytes doesn't fit in 64 bits, and would wrap around to a small one"
		[ Array new: 2 ** 61 ].
		[ Array new: 2 ** 61 + 1 ].
		[ Utf16String new: 2 ** 61 + 1 ].
		[ ByteArray new: SmallInteger maximum ].
		[ ByteArray new: 2 ** 31 ].
		[ ByteArray new: 2 ** 32 ].
		[ String new: SmallInteger maximum ]}
			do: [ :each | self should: each raise: OutOfMemoryError ].
	array := Array with: 1 with: 'two'.
	{16r20000000. 2 ** 61. 2 ** 61 + 1. SmallInteger maximum}
		do: [ :each | self should: [ array resize: each ] raise: OutOfMemoryError ].
	self assert: array equals: #( 1 'two' ).
	array := Array new: 1000 withAll: 3.
	self should: [ array resize: 16r20000000 ] raise: OutOfMemoryError.
	self assert: array size equals: 1000.
	self assert: array asSet equals: ( Set with: 3 )!

testOtOverflow
	| subject objects max events handler |
	subject := MemoryManager current.
	max := 16384.
	objects := Array new: max.
	events := OrderedCollection new.
	handler := [ :otSize | events addLast: otSize ].
	subject
		when: #otOverflow:
		send: #value:
		to: handler.
	subject compact.
	1 to: max do: [ :i | objects at: i put: Object new ].
	self assert: events notEmpty!

testStringTooLong
	"A string can't be larger than 2GB, so concatenating two strings can fail."

	| string |
	self skipUnless: [ self isLargeAddressAware ].
	string := AnsiString new: 16r20000000.
	self assert: ( string , 'abc' ) size equals: 16r20000003.
	string := AnsiString new: 16r40000000.
	self should: [ string , string ] raise: OutOfMemoryError! !

!MemoryManagerTest categoriesForMethods!
isLargeAddressAware!helpers!private! !
testBytesUsedByObject!public!unit tests! !
testCollectGarbageDeepChain!public!unit tests! !
testCollectGarbageLargeGraph!public!unit tests! !
testCompactFullObjectTable!public!unit tests! !
testFinalizeReferrerFirst!public!unit tests! !
testFreeDeepChain!public!unit tests! !
testInstanceStatsBytes!public!unit tests! !
testInstanceStatsOver1GB!public!unit tests! !
testMaxObjects!public!unit tests! !
testObjectTooLarge!public!unit tests! !
testOtOverflow!public!unit tests! !
testStringTooLong!public!unit tests! !
!

