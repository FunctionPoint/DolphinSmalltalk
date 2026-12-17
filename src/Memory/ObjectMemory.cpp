/******************************************************************************

	File: ObjectMemory.cpp

	Description:

	Object Memory management miscellaneous data and functions.

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "ConstantSpace.h"
#include "ObjectHeap.h"
#include "ObjectTable.h"
#include "Interpreter.h"
#include "OtePools.h"
#include "RcVm.h"
#include "VmException.h"
#include "ObjectPrinter.h"

// Smalltalk classes
#include "StString.h"
#include "StArray.h"
#include "StBlockClosure.h"
#include "StClassDescription.h"
#include "StContext.h"
#include "StMemoryManager.h"
#include "ErrorReport.h"

using namespace St;

///////////////////////////////////////////////////////////////////////////////
// Small functions used throughout the VM. Keep them above the pragma below,
// which would stop the compiler inlining them into their callers.

OteFlags ObjectMemory::FlagsFor( Spaces space )
{
	return m_spaceOteBits[ static_cast<space_t>( space ) ];
}

void ObjectMemory::MarkObject( Ote* ote )
{
	ote->m_flags.mark = m_spaceOteBits[ static_cast<space_t>( Spaces::Normal ) ].mark;
}

MemoryManager* ObjectMemory::GetMemoryManager()
{
	ASSERT( !Pointers.MemoryManager->m_oteClass->IsMetaclass() );
	return Pointers.MemoryManager->m_location;
}

hash_t ObjectMemory::NextIdentityHash()
{
	// Marsaglia's xorshift generator, which goes through every number but 0
	uint32_t next = m_nNextIdHash;
	next ^= next << 13;
	next ^= next >> 17;
	next ^= next << 5;
	m_nNextIdHash = next;
	return next >> ( 32 - HashBits );
}

uint32_t ObjectMemory::IdentityHashSeed()
{
	return m_nNextIdHash;
}

void ObjectMemory::SetIdentityHashSeed( uint32_t seed )
{
	// The generator can't leave 0
	m_nNextIdHash = seed != 0 ? seed : 1;
}

#ifdef _DEBUG
bool ObjectMemory::IsValidOop( Oop objectPointer )
{
	return IsIntegerObject( objectPointer ) || ObjectTable::Includes( FromOop<Ote*>( objectPointer ) );
}
#endif

///////////////////////////////////////////////////////////////////////////////
// Object tests and classes

bool ObjectMemory::IsPointers( Oop objectPointer )
{
	return !IsIntegerObject( objectPointer ) && FromOop<Ote*>( objectPointer )->IsPointers();
}

bool ObjectMemory::IsBytes( Oop objectPointer )
{
	return !IsIntegerObject( objectPointer ) && FromOop<Ote*>( objectPointer )->IsBytes();
}

BehaviorOte* ObjectMemory::FetchClassOf( Oop objectPointer )
{
	return !IsIntegerObject( objectPointer )
			   ? FromOop<Ote*>( objectPointer )->m_oteClass
			   : Pointers.ClassSmallInteger;
}

bool ObjectMemory::IsContext( const Ote* ote )
{
	const BehaviorOte* classPointer = ote->m_oteClass;
	return classPointer == Pointers.ClassContext;
}

// Answer whether the object with Oop objectPointer is an instance or subinstance
// of the Behavior object with Oop classPointer;
bool ObjectMemory::IsKindOf( Oop objectPointer, const BehaviorOte* classPointer )
{
	BehaviorOte* behaviorPointer = FetchClassOf( objectPointer );
	return InheritsFrom( behaviorPointer, classPointer );
}

ByteElementSize ObjectMemory::GetBytesElementSize( BytesOte* ote )
{
	ASSERT( ote->IsBytes() );

	int shift = 0;
	// Null-terminated classes (strings) have an encoding size
	// TODO: Should be using revised InstanceSpec here, not string encoding
	if( ote->m_flags.weakOrZ )
		shift = (int) reinterpret_cast<const StringClass*>( ote->m_oteClass->m_location )->Encoding() << 1;
	return static_cast<ByteElementSize>( ( 0x90 >> shift ) & 0x3 );
}

///////////////////////////////////////////////////////////////////////////////
// Reference counting

void ObjectMemory::CountUp( Oop objectPointer )
{
	if( !IsIntegerObject( objectPointer ) )
		FromOop<Ote*>( objectPointer )->CountUp();
}

void ObjectMemory::CountDown( Oop rootObjectPointer )
{
	if( !IsIntegerObject( rootObjectPointer ) )
		FromOop<Ote*>( rootObjectPointer )->CountDown();
}

///////////////////////////////////////////////////////////////////////////////
// Object access

// Useful for overwriting structure members
void ObjectMemory::StorePointerWithValue( Oop& oopSlot, Oop oopValue )
{
	CountUp( oopValue ); // Increase the reference count on stored object
	Oop oldValue = oopSlot;
	oopSlot = oopValue;
	CountDown( oldValue );
}

// Useful for overwriting structure members
void ObjectMemory::StorePointerWithUnrefCntdValue( Oop& oopSlot, Oop oopValue )
{
	Oop oldValue = oopSlot;
	oopSlot = oopValue;
	CountDown( oldValue );
}

// Useful for overwriting structure members
void ObjectMemory::StorePointerWithValue( Ote*& oteSlot, Ote* oteValue )
{
	oteValue->CountUp(); // Increase the reference count on stored object
	Ote* oteOldValue = oteSlot;
	oteSlot = oteValue;
	oteOldValue->CountDown();
}

void ObjectMemory::StorePointerWithValue( Oop& oopSlot, Ote* oteValue )
{
	// Sadly compiler refuses to inline the count up code, and macro seems to generate
	// bad code(!) so inline by hand
	oteValue->CountUp(); // Increase the reference count on stored object
	Oop oldValue = oopSlot;
	oopSlot = ToOop( oteValue );
	CountDown( oldValue );
}

void ObjectMemory::NilOutPointer( Ote*& ote )
{
	Ote* oldValue = ote;
	ote = reinterpret_cast<Ote*>( Pointers.Nil.get() );
	oldValue->CountDown();
}

uint8_t* ObjectMemory::ByteAddressOfObject( Oop& objectPointer )
{
	if( !IsIntegerObject( objectPointer ) ) {
		Ote* ote = FromOop<Ote*>( objectPointer );
		return reinterpret_cast<uint8_t*>( ote->m_location );
	} else {
		return reinterpret_cast<uint8_t*>( &objectPointer );
	}
}

// Answers the address of the first byte of the contents of an object
// For SmallIntegers, which are sometimes used to encode 3 bytes, this is the
// address of the first after the low byte (which holds the SmallInteger flag and
// is therefore unusable). For non-SmallIntegers, it is the address of the first
// byte after the header.
uint8_t* ObjectMemory::ByteAddressOfObjectContents( Oop& objectPointer )
{
	if( !IsIntegerObject( objectPointer ) ) {
		BytesOte* oteBytes = FromOop<BytesOte*>( objectPointer );
		return oteBytes->m_location->m_fields;
	} else {
		return reinterpret_cast<uint8_t*>( &objectPointer );
	}
}

// Compile auto inlining is too stupid
#pragma auto_inline( off )

/*const*/ VmPointers Pointers;

uint32_t ObjectMemory::m_nNextIdHash;

OteFlags ObjectMemory::m_spaceOteBits[ OteFlags::NumSpaces ];

void ObjectMemory::OneWayBecome( Ote* ote1, Ote* ote2 )
{
	Interpreter::ResizeActiveProcess();
	ZeroCountTable::Reconcile();

#ifdef DEBUG_CHECK_MEMORY
	Interpreter::CheckReferences();
#endif

	const Oop oop1 = ToOop( ote1 );
	const Oop oop2 = ToOop( ote2 );

	ASSERT( !IsIntegerObject( oop1 ) );
	ASSERT( !IsIntegerObject( oop2 ) );

	size_t range = ObjectTable::Size() / Interpreter::NumberOfProcessors();
	concurrency::parallel_for_each( ObjectTable::Begin(), ObjectTable::End(), [ & ]( Ote& ote ) {
		if (!ote.IsFree())
		{
			// Must do class separately as in the OT
			if (ote.m_oteClass == reinterpret_cast<const BehaviorOte*>(ote1))
				ote.m_oteClass = reinterpret_cast<BehaviorOte*>(ote2);

			if (ote.IsPointers())
			{
				VariantObject* obj = static_cast<VariantObject*>(ote.m_location);
				const size_t lastPointer = ote.PointersSize();
				for (size_t j = 0; j < lastPointer; j++)
				{
					Oop fieldPointer = obj->m_fields[j];
					if (fieldPointer == oop1)
						obj->m_fields[j] = oop2;
				}
			}
		} }, concurrency::simple_partitioner( max( range, 16384 ) ) );

	unsigned newCount = ote1->m_count + ote2->m_count;
	if( newCount > Ote::maxCount )
		ote2->BeSticky();
	else
		ote2->m_count = static_cast<uint8_t>( newCount );

	// The old object must be placed in the ZCT since all references have been lost
	// (we place it in the ZCT rather than free it, since it may reference other objects
	// that are in the stack but are otherwise unreferenced)
	ote1->m_count = 1;
	ote1->CountDown();

#ifdef DEBUG_CHECK_MEMORY
	Interpreter::CheckReferences();
#endif
}

bool ObjectMemory::IsBehavior( Oop objectPointer )
{
	return !IsIntegerObject( objectPointer ) && FromOop<Ote*>( objectPointer )->IsBehavior();
}

bool ObjectMemory::IsMetaclass( const Ote* ote )
{
	return ote->IsMetaclass();
}

bool ObjectMemory::InheritsFrom( const BehaviorOte* behaviorPointer, const BehaviorOte* classPointer )
{
	ASSERT( IsBehavior( ToOop( classPointer ) ) );
	ASSERT( IsBehavior( ToOop( behaviorPointer ) ) );

	// This loop should optimize nicely because the compiler can see that there is
	// no aliasing and that the loop condiations are therefore invariant
	const Oop nil = Oop( Pointers.Nil );
	while( behaviorPointer != classPointer ) {
		Behavior* behavior = behaviorPointer->m_location;
		// Coded for speed rather than beauty !
		if( ToOop( behaviorPointer ) == nil )
			return false;
		behaviorPointer = behavior->m_superclass;
	}
	return true;
}

OteFlags ObjectMemory::NextMark()
{
	OteFlags oldMark = m_spaceOteBits[ static_cast<space_t>( Spaces::Normal ) ];
	// Toggle the "visited" mark - all objects will then have previous mark
	BOOL newMark = oldMark.mark ? FALSE : TRUE;
	for( auto i = 0u; i < OteFlags::NumSpaces; i++ )
		m_spaceOteBits[ i ].mark = newMark;
	return oldMark;
}

void ObjectMemory::AddVmRefs()
{
	// Deliberately max out ref. counts of VM ref'd objects so that ref. counting ops
	// not needed
	Array* globalPointers = (Array*) &_Pointers;
	const auto loopEnd = NumPointers;
	for( auto i = 0u; i < loopEnd; i++ ) {
		Oop obj = globalPointers->m_elements[ i ];
		if( !IsIntegerObject( obj ) )
			FromOop<Ote*>( obj )->BeSticky();
	}
}

///////////////////////////////////////////////////////////////////////////////
//	Initialization

// The interpreter (InterpreterBytecodeLoop.cpp) assumes these
static_assert( sizeof( Oop ) == sizeof( uint32_t ) );
static_assert( sizeof( InstanceSpecification ) == sizeof( Oop ) );
static_assert( sizeof( Ote ) == 24 );
static_assert( sizeof( OteFlags ) == 1 );
static_assert( sizeof( count_t ) == 1 );
static_assert( sizeof( hash_t ) == 4 );
static_assert( sizeof( StMethodHeader ) == sizeof( Oop ) );
static_assert( OteFlags::NumSpaces <= 8 );
static_assert( Context::FixedSize == 2 );
static_assert( BlockClosure::FixedSize == 5 );
static_assert( sizeof( BlockCopyExtension ) == sizeof( uint32_t ) );

bool ObjectMemory::Initialize()
{
	if( !CheckPageSize() )
		return false;

	if( !ZeroCountTable::Initialize() )
		return false;

	ObjectHeap::Initialize();

	m_nNextIdHash = 1 << 16 | 1;

	// N.B. By default the blank flags of NormalSpace is set up for pointer objects
	// as these are more frequently allocated

	for( auto i = 0; i < OteFlags::NumSpaces; i++ ) {
		m_spaceOteBits[ i ].free = FALSE;
		m_spaceOteBits[ i ].pointer = TRUE;
		m_spaceOteBits[ i ].mark = FALSE; // Initial mark is set from Pointers.Nil later
		m_spaceOteBits[ i ].finalize = FALSE;
		m_spaceOteBits[ i ].weakOrZ = FALSE;
		m_spaceOteBits[ i ].space = i;
	}

	// Certain spaces contain byte objects
	m_spaceOteBits[ static_cast<space_t>( Spaces::Dwords ) ].pointer = FALSE;
	m_spaceOteBits[ static_cast<space_t>( Spaces::Qwords ) ].pointer = FALSE;
	m_spaceOteBits[ static_cast<space_t>( Spaces::Floats ) ].pointer = FALSE;

	// The image loader fills in the constant space
	ConstantSpace::MakeWritable();

	return true;
}

bool ObjectMemory::CheckPageSize()
{
	SYSTEM_INFO sysInfo;
	::GetSystemInfo( &sysInfo );
	if( sysInfo.dwPageSize != PageSize || sysInfo.dwAllocationGranularity != AllocationGranularity ) {
		ErrorReport::Report( IDP_BAD_SYS_INFO, sysInfo.dwPageSize, sysInfo.dwAllocationGranularity, PageSize, AllocationGranularity );
		return false;
	}

	return true;
}

void ObjectMemory::InitializeMemoryManager()
{
	MemoryManager* memMan = GetMemoryManager();

	// This is useful for image to know for launching processes (setting up the launch blocks
	// initial IP) and by not hardcoding it in the image we can avoid the problems I always
	// seem to get into when I change it.
	memMan->m_objectHeaderSize = IntegerObjectOf( SizeOfPointers( 0 ) );
	memMan->m_maxObjects = IntegerObjectOf( ObjectTable::MaxSize() );
}

///////////////////////////////////////////////////////////////////////////////
//	Cleanup

void ObjectMemory::Terminate()
{
	//	ASSERT(!m_nInCritSection);		// A thread is still running, or other problem
	//	::DeleteCriticalSection(&m_csAsyncProtect);

	// Free up all the memory used by the object table. We need to call this
	// before the statically allocated object is destroyed to avoid spurious
	// messages from the heap about lost memory allocations.
	// Deallocate all objects that need deallocating to avoid leaking when loaded in-proc
	if( ObjectTable::Size() != 0 ) {
		const Ote* pEnd = ObjectTable::End();
		for( Ote* ote = ObjectTable::At( ObjectTable::NumPermanent ); ote < pEnd; ote++ ) {
			if( !ote->IsFree() ) {
				Spaces space = ote->HeapSpace();
				bool bNeedsDealloc = space != Spaces::Pools || ( ote->SizeWithTerminator() > ObjectHeap::MaxPooledSize );

				if( bNeedsDealloc ) {
					ote->m_count = 0; // To avoid assertion
					Deallocate( ote );
				}
			}
		}
	}

	// Clean up the OTE pools before object table is deleted
	OtePools::Clear();

	ObjectHeap::Terminate();

	ObjectTable::Release();
}

/*
void ObjectMemory::Reset()
{
	Terminate();
	Initialize();
}
*/

size_t ObjectMemory::OopsUsed()
{
	return ObjectTable::Size() - ObjectTable::CountFree() - OtePools::FreeCount();
}
