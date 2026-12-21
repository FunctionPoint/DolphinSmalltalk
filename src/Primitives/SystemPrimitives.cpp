/******************************************************************************

	File: SystemPrimitives.cpp

	Description:

	The primitives of the session and the VM as a whole (class
	SystemPrimitives).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "ConstantSpace.h"
#include "Interpreter.h"
#include "ImageSaver.h"
#include "SystemPrimitives.h"
#include "VirtualMachine.h"
#include "FatalExit.h"

// Smalltalk classes
#include "StArray.h"
#include "StString.h"

#include "Utf16StringBuffer.h"

using namespace St;

Oop* SystemPrimitives::Snapshot( Oop* const sp, primargcount_t )
{
	Oop arg = *( sp - 3 );
	if( IsIntegerObject( arg ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );

	Ote* oteArg = FromOop<Ote*>( arg );
	const wchar_t* szFileName;
	if( oteArg == Pointers.Nil )
		szFileName = nullptr;
	else if( !oteArg->IsNullTerminated() )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );

	Utf16StringBuffer buf;
	StringEncoding encoding = oteArg->m_oteClass->m_location->m_instanceSpec.encoding;
	switch( encoding ) {
	case StringEncoding::Ansi:
		buf.FromBytes( VirtualMachine::Current().Characters().AnsiCodePage(), reinterpret_cast<AnsiStringOte*>( oteArg )->m_location->m_characters, oteArg->Size() );
		szFileName = buf;
		break;
	case StringEncoding::Utf8:
		buf.FromBytes( CP_UTF8, ( LPCCH ) reinterpret_cast<Utf8StringOte*>( oteArg )->m_location->m_characters, oteArg->Size() );
		szFileName = buf;
		break;
	case StringEncoding::Utf16:
		szFileName = (const wchar_t*) reinterpret_cast<Utf16StringOte*>( oteArg )->m_location->m_characters;
		break;
	case StringEncoding::Utf32:
		return Primitive::Failure( _PrimitiveFailureCode::NotSupported );

	default:
		__assume( false );
		return Primitive::Failure( _PrimitiveFailureCode::AssertionFailure );
	}

	bool bBackup = FromOop<Ote*>( *( sp - 2 ) ) == Pointers.True;

	// The third argument (*( sp - 1 )) was the compression level. Compressed images are no longer supported, so it's
	// ignored and the image is always saved uncompressed.

	SmallUinteger nMaxObjects = 0;
	Oop oopMaxObjects = *sp;
	if( IsIntegerObject( oopMaxObjects ) )
		nMaxObjects = IntegerValueOf( oopMaxObjects );

	// N.B. It is not necessary to clear down the memory pools as the free list is rebuild on every image
	// load and the pool members, though not on the free list at present, are marked as free entries
	// in the object table

	// Store the active frame of the active process before saving so available on image reload
	// We're not actually suspending the process now, but it appears like that to the snapshotted
	// image on restarting
	Interpreter::m_registers.PrepareToSuspendProcess();

	_PrimitiveFailureCode saveResult = ImageSaver().Save( szFileName, bBackup, nMaxObjects );

	return saveResult == _PrimitiveFailureCode::NoError ? Interpreter::PrimitiveSuccess( 4 ) : Primitive::Failure( saveResult );
}

// Register an object with the VM, whatever the receiver
Oop* SystemPrimitives::RegistryAtPut( Oop* const sp, primargcount_t )
{
	Oop oopIndex = *( sp - 1 );
	if( !IsIntegerObject( oopIndex ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );

	SmallUinteger which = IntegerValueOf( oopIndex );
	if( which <= 0 || which > NumPointers )
		return Primitive::Failure( _PrimitiveFailureCode::OutOfBounds ); // out of bounds

	// top of stack is value to be put
	Oop oopValue = *sp;

	if( !IsIntegerObject( oopValue ) )
		FromOop<Ote*>( oopValue )->BeSticky();

	ConstantSpace::MakeWritable();
	Array* registry = reinterpret_cast<Array*>( &_Pointers );
	ObjectMemory::StorePointerWithValue( registry->m_elements[ which - 1 ], oopValue );
	ConstantSpace::MakeReadOnly();

	return sp - 2;
}

// Answers the old sample interval.
// If the new interval is 0, simply resets the counter.
// If the new interval is < 0, turns off the input polling
Oop* SystemPrimitives::SampleInterval( Oop* const sp, primargcount_t )
{
	Oop argPointer = *sp;
	if( !IsIntegerObject( argPointer ) )
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 ); // Must be an SmallInteger

	Oop oldInterval = IntegerObjectOf( VirtualMachine::Current().Sampler().Interval() );
	SmallInteger newInterval = IntegerValueOf( argPointer );

	if( newInterval < 0 )
		VirtualMachine::Current().Sampler().CancelTimer();
	else
		VirtualMachine::Current().Sampler().SetTimer( newInterval );

	VirtualMachine::Current().Sampler().ResetPollCounter();

	// And ensure pressed bit of async key state is reset
	InputSampler::IsUserBreakRequested();

	*( sp - 1 ) = oldInterval;
	return sp - 1;
}

Oop* SystemPrimitives::Quit( Oop* const sp, primargcount_t )
{
	FatalExit::Exit( static_cast<int>( IntegerValueOf( *sp ) ) );
}
