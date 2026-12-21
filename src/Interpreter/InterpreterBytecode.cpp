/******************************************************************************

	File: InterpreterBytecode.cpp

	Description:

	Implementation of the Interpreter class' byte code interpretation
	methods.

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "Interpreter.h"
#include "PrimitivesTable.h"
#include "OtePools.h"
#include "AsyncEvents.h"
#include "Diagnostics.h"
#include "CrashDump.h"
#include "FatalExit.h"
#include "RcVm.h"
#include "VirtualMachine.h"

#include "VmException.h"

// This module is all about the execution machinery of the VM
#include "StBehavior.h"
#include "StProcess.h"
#include "StMethod.h"
#include "StMessage.h"
#include "StArray.h"
#include "StHashedCollection.h" // For MethodDictionary
#include "StContext.h"
#include "StBlockClosure.h"
#include "StAssociation.h"

#include "ObjectPrinter.h"

#ifdef _DEBUG
#include "StClassDescription.h"
#endif

// The shortcut primitives for methods that only return self, a literal, a static or an instance variable, or set an
// instance variable. Their performance matters to the system as a whole.
using namespace St;

Oop* Interpreter::PrimitiveReturnSelf( Oop* const sp, primargcount_t argCount )
{
	// This arrangement avoids any conditional jumps (although the compiler may optimize it differently)
	Oop* newSp = sp - argCount;
	return m_bStepping ? Primitive::Failure( _PrimitiveFailureCode::DebugStep ) : newSp;
}

Oop* Interpreter::PrimitiveReturnLiteralZero( Oop* const sp, primargcount_t argCount )
{
	Oop literalZero = m_registers.m_oopNewMethod->m_location->m_aLiterals[ 0 ];
	Oop* newSp = sp - argCount;
	if( !m_bStepping ) {
		*newSp = literalZero;
		return newSp;
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::DebugStep );
	}
}

Oop* Interpreter::PrimitiveReturnStaticZero( Oop* const sp, primargcount_t argCount )
{
	auto staticZero = FromOop<VariableBindingOte*>( m_registers.m_oopNewMethod->m_location->m_aLiterals[ 0 ] );
	if( !m_bStepping ) {
		Oop* newSp = sp - argCount;
		*newSp = staticZero->m_location->m_value;
		return newSp;
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::DebugStep );
	}
}

Oop* Interpreter::PrimitiveReturnInstVar( Oop* const sp, primargcount_t )
{
	auto byteCodes = m_registers.m_oopNewMethod->m_location->m_packedByteCodes;
	PointersOte* oteReceiver = FromOop<PointersOte*>( *sp );
	auto receiver = oteReceiver->m_location;
	if( !m_bStepping ) {

		*sp = receiver->m_fields[ byteCodes.third ];
		return sp;
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::DebugStep );
	}
}

Oop* Interpreter::PrimitiveSetInstVar( Oop* const sp, primargcount_t )
{
	MethodOte* oteSetter = m_registers.m_oopNewMethod;
	if( !m_bStepping ) {
		auto pMethod = oteSetter->m_location;
		PointersOte* oteReceiver = FromOop<PointersOte*>( *( sp - 1 ) );
		if( !oteReceiver->IsImmutable() ) {
			ObjectMemory::StorePointerWithValue( oteReceiver->m_location->m_fields[ pMethod->m_packedByteCodes.third ], *sp );
			return sp - 1;
		} else
			return Primitive::Failure( _PrimitiveFailureCode::AccessViolation );
	} else {
		return Primitive::Failure( _PrimitiveFailureCode::DebugStep );
	}
}

Oop* Interpreter::PrimitiveSetMutableInstVar( Oop* const sp, primargcount_t )
{
	MethodOte* oteSetter = m_registers.m_oopNewMethod;
	auto pMethod = oteSetter->m_location;
	PointersOte* oteReceiver = FromOop<PointersOte*>( *( sp - 1 ) );
	ObjectMemory::StorePointerWithValue( oteReceiver->m_location->m_fields[ pMethod->m_packedByteCodes.third ], *sp );
	return sp - 1;
}

// In order to keep the message lookup routines 'tight' we ensure that the infrequently executed code
// is in separate routines that will not get inlined. This can make a significant difference to the
// performance of the system (as we've discovered).
#pragma auto_inline( off )

//=============
// Method Lookup
//=============

inline BOOL Interpreter::SampleInput()
{
	if( VirtualMachine::Current().Sampler().PollInput() ) {
#ifdef _DEBUG
		CrashDump::TraceStatus( L"User Interrupt" );
#endif
		VmInterrupts::Queue( VmInterrupt::UserInterrupt, Oop( Pointers.Nil ) );
	}

	return VirtualMachine::Current().Events().IsPending();
}

BOOL Interpreter::BytecodePoll()
{
	if( VirtualMachine::Current().Sampler().IsPollDue() && !m_bStepping )
		SampleInput();

	return CheckProcessSwitch();
}

BOOL Interpreter::MsgSendPoll()
{
	if( VirtualMachine::Current().Sampler().IsPollDue() ) {
		if( m_bStepping ) {
			if( VirtualMachine::Current().Sampler().CountStep() )
				VirtualMachine::Current().Events().DisableInterrupts( false );
		}
		// MUST NOT do a PeekMessage here, as this causes synchronisation problems
		// if currently processing a message
		else
			SampleInput();
	}

	return CheckProcessSwitch();
}

MethodCache::Entry* Interpreter::FindNewMethodInClass( BehaviorOte* classPointer, const argcount_t argCount )
{
	ASSERT( ObjectMemory::IsBehavior( ToOop( classPointer ) ) );

	SymbolOte* oteSelector = m_oopMessageSelector;

	MethodCache::Entry* pEntry = MethodCache::SlotFor( classPointer, oteSelector );
	if( pEntry->classPointer == classPointer && pEntry->selector == oteSelector ) {
#ifdef _DEBUG
		MethodCache::RecordHit();
		{
			if( ExecutionTrace::Level() ) {
				MethodOte* oteMethod = pEntry->method;
				tracelock lock( Trace() );
				Trace() << L"Found method " << classPointer << L">>" << oteSelector << " (" << oteMethod << L") in cache\n";
			}
		}
#endif

		return pEntry;
	}

	return FindNewMethodInClassNoCache( classPointer, argCount );
}

MethodCache::Entry* Interpreter::FindNewMethodInClassNoCache( BehaviorOte* classPointer, const argcount_t argCount )
{
	assert( argCount < 256 );

	SymbolOte* targetSelector = m_oopMessageSelector; // Loop invariant

// class/selector pair not in cache
#ifdef _DEBUG
	MethodCache::RecordMiss();
#endif

	// Lookup the method in the dictionaries of the class & superclass chain
	// Here we manually inline the lookup method for performance reasons as compiler
	// will not inline everything we need from separate routines.
	const BehaviorOte* currentClass = classPointer;
	const SmallUinteger targetSelectorHash = targetSelector->m_idHash;
	const Oop nil = Oop( Pointers.Nil );
	do {
		Behavior* behavior = currentClass->m_location;
		const MethodDictOte* methodDictionary = behavior->m_methodDictionary;
		if( ToOop( methodDictionary ) != nil ) {
			// mask is the number of keys in the dictionary (which is pointer size - header - 2) minus 1
			// as the size is a power of 2, thus we can avoid a modulus operation which is relatively slow
			// requiring a division instruction
			SmallUinteger lastKeyIndex = static_cast<SmallUinteger>( methodDictionary->PointersSize() - ( ObjectHeaderSize + MethodDictionary::FixedSize + 1 ) );
			SmallUinteger index = targetSelectorHash & lastKeyIndex;
			MethodDictionary* dict = methodDictionary->m_location;

			bool wrapped = false;
			const SymbolOte* nextSelector;
			while( ToOop( nextSelector = dict->m_selectors[ index ] ) != nil ) {
				if( nextSelector == targetSelector ) {
					// MethodDictionary is IdentityDictionary, which store values as an Array
					const ArrayOte* methodArray = dict->m_methods;
					assert( methodArray->m_oteClass == Pointers.ClassArray );
					MethodOte* methodPointer = FromOop<MethodOte*>( methodArray->m_location->m_elements[ index ] );
					assert( ObjectMemory::IsKindOf( methodPointer, Pointers.ClassCompiledMethod ) );

					// Write back into the cache
					MethodCache::Entry* pEntry = MethodCache::Add( classPointer, targetSelector, methodPointer, primitivesTable[ methodPointer->m_location->m_header.primitiveIndex ] );

#ifdef _DEBUG
					{
						if( abs( ExecutionTrace::Level() ) > 1 ) {
							tracelock lock( Trace() );
							Trace() << L"Found method " << classPointer << L">>" << targetSelector << L" (" << methodPointer << L")" << std::endl;
						}
					}
#endif
					return pEntry;
				} else if( ++index > lastKeyIndex ) {
					// Our IdentityDictionaries should not wrap around more than once, as they
					// are guaranteed to contain empty slots, however there are a couple of corner
					// cases where the dictonaries can be temporarily full after adding a new
					// element that takes the last slot (e.g. adding 2nd element to dict of capacity 2)
					if( wrapped )
						break;
					wrapped = true;
					index = 0;
				}
			}
		}
		currentClass = behavior->m_superclass;
	} while( ToOop( currentClass ) != nil );

	// The message was not understood, send a #doesNotUnderstand: to the receiver.
	return MessageNotUnderstood( classPointer, argCount );
}

// Send #doesNotUnderstand: instead, with the message as its argument
__declspec( noinline ) MethodCache::Entry* Interpreter::MessageNotUnderstood( BehaviorOte* classPointer, const argcount_t argCount )
{
#ifdef _DEBUG
	{
		tracelock lock( Trace() );
		Trace() << classPointer << L" does not understand " << m_oopMessageSelector << std::endl
				<< std::ends;
	}
#endif

	// Check for recursive not understood error
	if( m_oopMessageSelector == Pointers.DoesNotUnderstandSelector )
		FatalExit::Raise( IDP_RECURSIVE_DNU, classPointer, m_oopMessageSelector->m_location->m_characters );

	CreateActualMessage( argCount );
	m_oopMessageSelector = Pointers.DoesNotUnderstandSelector;
	// Recursively invoke to find #doesNotUnderstand: in class
	return FindNewMethodInClass( classPointer, 1 );
}

// Translate args on stack to a message containing an array of arguments
void Interpreter::CreateActualMessage( const argcount_t argCount )
{
	MessageOte* messagePointer = Message::NewUninitialized();
	Message* message = messagePointer->m_location;
	message->m_selector = m_oopMessageSelector;
	message->m_selector->CountUp();
	message->m_args = Array::NewUninitialized( argCount );
	message->m_args->m_count = 1;
	Array* args = message->m_args->m_location;

	Oop* const sp = m_registers.m_stackPointer - argCount + 1;

	// Transfer the arguments off the stack to the array
	const auto loopEnd = argCount;
	for( auto i = 0u; i < loopEnd; i++ ) {
		Oop oopArg = sp[ i ];
		ObjectMemory::CountUp( oopArg );
		args->m_elements[ i ] = oopArg;
	}

	*sp = ToOop( messagePointer );
	m_registers.m_stackPointer = sp;
	ZeroCountTable::Add( (Ote*) messagePointer );
}

// Departure from Smalltalk-80 here in that we send the cannotReturn: selector to the Processor
// rather than the current active context, because our current active contexts are stack frames
// not objects
void Interpreter::InvalidReturn( Oop resultPointer )
{
	m_registers.PushObject( (Ote*) Pointers.Scheduler ); // Receiver of cannotReturn
	m_registers.Push( resultPointer );
	SendSelectorArgumentCount( Pointers.CannotReturnSelector, 1 );
}

void Interpreter::ReturnValueToCaller( Oop resultPointer, Oop frameIndex )
{
	const Process* const pProcess = m_registers.m_pActiveProcess;
	StackFrame* pFrameFrom = m_registers.m_pActiveFrame;
	StackFrame* pFrameTo = pProcess->FrameAt( frameIndex );

	m_registers.m_pActiveFrame = pFrameTo;

	if( !IsIntegerObject( pFrameFrom->m_environment ) ) {
		Context* context = FromOop<ContextOte*>( pFrameFrom->m_environment )->m_location;
		if( IsIntegerObject( context->m_frame ) )
			context->m_frame = ZeroPointer;
	}

	Oop* targetSp = pProcess->SlotAt( pFrameTo->m_sp );

	*( targetSp + 1 ) = resultPointer;
	m_registers.m_stackPointer = targetSp + 1;

	MethodOte* oteMethod = pFrameTo->m_method;
	CompiledMethod* method = oteMethod->m_location;
	m_registers.m_pMethod = method;
	m_registers.m_instructionPointer = IntegerValueOf( pFrameTo->m_ip ) + ObjectMemory::ByteAddressOfObject( method->m_byteCodes );

	m_registers.m_basePointer = pProcess->SlotAt( pFrameTo->m_bp );
}

// Return to the frame with the stack index frameIndex, unwinding the frames above it
void Interpreter::NonLocalReturnValueTo( Oop resultPointer, Oop frameIndex )
{
	// This is no longer a valid assertion, because the VM callback exits may perform long
	// returns from non-block contexts (even stack frames)
	// ASSERT(IsBlockContext(activeContext));

	const Process* const pProcess = ActualActiveProcess();
	StackFrame* pActiveFrame = m_registers.m_pActiveFrame;
	if( frameIndex > m_registers.ActiveFrameOop() || frameIndex <= ZeroPointer ) {
		InvalidReturn( resultPointer );
		return;
	}

	// We do no ref. counting of result now, as this is taken
	// care of by the caller in the most efficient way for the
	// value being returned. Basically we assume its ref. count
	// is correct as it stands

	// Unwind contexts down to nearest unwind block

	// Start from the caller of the current stack frame, ax we'll be calling
	// the local return routine which will deal with the stack frame itself
	// Note that we also leave all stack nilling to that routine
	Oop caller = pActiveFrame->m_caller;
	do {
		ASSERT( caller != Oop( Pointers.Nil ) && IsIntegerObject( caller ) );
		StackFrame* pCallingFrame = pProcess->FrameAt( caller );

		if( !pCallingFrame->IsBlockFrame() ) {
			Oop* bp = pProcess->SlotAt( pCallingFrame->m_bp );
			Oop oopReceiver = *( bp - 1 );
			// Is it a marked frame?
			if( oopReceiver == Oop( Pointers.MarkedBlock ) ) {
				Oop* sp = pProcess->SlotAt( pCallingFrame->m_sp );
				oopReceiver = *( sp + 1 );
				assert( ObjectMemory::FetchClassOf( oopReceiver ) == Pointers.ClassBlockClosure );
				// Restore the protected block as the receiver of the #ifCurtailed: message
				*( bp - 1 ) = oopReceiver;

				// Grab the unwind block and return it to the ifCurtailed: frame as the result
				Oop unwindBlock = *( sp + 2 );
				assert( ObjectMemory::FetchClassOf( unwindBlock ) == Pointers.ClassBlockClosure );

				ReturnValueToCaller( unwindBlock, caller );

				// Now push the real result and the frame index onto the stack as the arguments to the
				// unwind block which is already there (from above). No ref. counting needed
				sp = m_registers.m_stackPointer;

				*( sp + 1 ) = resultPointer;

				// Push the frame to return to
				*( sp + 2 ) = frameIndex;

				// Invoke the two arg unwind block
				m_registers.m_stackPointer = PrimitiveValue( sp + 2, 2 );
				return;
			}

			if( !IsIntegerObject( pCallingFrame->m_environment ) ) {
				const ContextOte* oteEnv = FromOop<ContextOte*>( pCallingFrame->m_environment );

				// Note that we should not be here if the environment is a block closure
				ASSERT( oteEnv->m_oteClass == Pointers.ClassContext );

				// It's a full MethodContext, mark it as having returned
				Context* ctx = oteEnv->m_location;
				ASSERT( IsIntegerObject( ctx->m_outer ) );

				ctx->m_frame = ZeroPointer;
			}
		}

		// Unwind the current frame down to the next

		caller = pCallingFrame->m_caller;
	} while( frameIndex != caller );

	ReturnValueToCaller( resultPointer, frameIndex );
}

// Create a new Block from the current active frame with the specified number of arguments
BlockOte* Interpreter::BlockCopy( BlockCopyExtension extension )
{
	// Note that every field of the context must be assigned, because the block
	// may come from the context cache
	BlockOte* oteBlock;

	const unsigned nValuesToCopy = extension.copiedValuesCount;

	if( nValuesToCopy <= BlockClosure::MaxCopiedValues ) {
		oteBlock = reinterpret_cast<BlockOte*>( OtePools::Blocks().NewPointerObject( Pointers.ClassBlockClosure,
																					 BlockClosure::FixedSize + BlockClosure::MaxCopiedValues, Spaces::Blocks ) );
		oteBlock->SetSize( SizeOfPointers( BlockClosure::FixedSize + nValuesToCopy ) );
	} else {
		// Too large for context pool, so allocate as if a normal object
		oteBlock = reinterpret_cast<BlockOte*>( ObjectMemory::NewPointerObject( Pointers.ClassBlockClosure, BlockClosure::FixedSize + nValuesToCopy ) );
	}

	BlockClosure* pBlock = oteBlock->m_location;

	*reinterpret_cast<Oop*>( &pBlock->m_info ) = ZeroPointer;
	pBlock->m_info.isInteger = 1;
	pBlock->m_info.argumentCount = extension.argCount;
	pBlock->m_info.stackTempsCount = extension.stackTempsCount;
	pBlock->m_info.envTempsCount = extension.envTempsCount;

	if( nValuesToCopy > 0 ) {
		Oop* sp = m_registers.m_stackPointer;
		unsigned i = 0;
		do {
			Oop copiedValue = *( sp-- );
			// We must count up the value, since we are storing it into a heap object, and the stack refs
			// are not counted while the process is active
			ObjectMemory::CountUp( copiedValue );
			pBlock->m_copiedValues[ i ] = copiedValue;
			i++;
		} while( i < nValuesToCopy );
		m_registers.m_stackPointer = sp;
	}

	StackFrame* frame = ActiveFrame();

	if( extension.needsSelf ) {
		Oop receiver = *( m_registers.m_basePointer - 1 );
		pBlock->m_receiver = receiver;
		ObjectMemory::CountUp( receiver );
	} else {
		pBlock->m_receiver = Oop( Pointers.Nil );
	}

	pBlock->m_method = frame->m_method;
	pBlock->m_method->CountUp();

	if( !extension.needsOuter ) {
		pBlock->m_outer = Pointers.Nil;
	} else {
		Ote* outerPointer = FromOop<Ote*>( frame->m_environment );
		// If this assertion fires its a clean block, which we don't expect at present
		assert( !IsIntegerObject( outerPointer ) );

		// An optimisation is that if a nested block that requires an outer pointer
		// is nested within a block that does not itself require a context (i.e. it has
		// no shared temps of its own), then that will not cause a needless Context
		// to be allocated for the outer block. In order to be able to locate the outer
		// pointer (which the outer block must, however, have set), the block itself
		// is stored in the environment slot of the calling stack frame. The compiler knows
		// about this, and when creating "Push Outer" instructions, it counts only those
		// scopes which require contexts when calculating the depths.
		if( outerPointer->m_oteClass == Pointers.ClassBlockClosure ) {
			BlockClosure* outerBlock = static_cast<BlockClosure*>( outerPointer->m_location );
			outerPointer = outerBlock->m_outer;
		}

		pBlock->m_outer = outerPointer;
		assert( !outerPointer->IsFree() );
		assert( outerPointer->m_oteClass == Pointers.ClassContext );
		// We've added a heap object to home context so we must count it
		outerPointer->CountUp();
	}

	// Set up the initial IP
	unsigned initialIp =
		static_cast<unsigned>( m_registers.m_instructionPointer - FromOop<BytesOte*>( m_registers.m_pMethod->m_byteCodes )->m_location->m_fields + 1 );
	pBlock->m_initialIp = IntegerObjectOf( initialIp );

	return oteBlock;
}

///////////////////////////////////////////////////////////////////////////////
// We only use these routines for the canUnderstand primitive since the method
// lookup is expanded by hand inline for optimum performance
//

MethodOte* Interpreter::LookupMethod( BehaviorOte* classPointer, SymbolOte* targetSelector )
{
	ASSERT( ObjectMemory::IsBehavior( ToOop( classPointer ) ) );

	const MethodCache::Entry* pEntry = MethodCache::SlotFor( classPointer, targetSelector );
	if( pEntry->classPointer == classPointer ) {
		MethodOte* oteMethod = pEntry->method;
		if( oteMethod->m_location->m_selector == targetSelector )
			return oteMethod;
	}

	// Lookup the method in the dictionaries of the class & superclass chain
	// Here we manually inline the lookup method for performance reasons as compiler
	// will not inline both lookupMethodInClass and lookupMethodInDictionary
	const BehaviorOte* currentClass = classPointer;
	const SmallUinteger targetSelectorHash = targetSelector->m_idHash;
	const Oop nil = Oop( Pointers.Nil );
	do {
		const Behavior* current = currentClass->m_location;
		const MethodDictOte* methodDictionary = current->m_methodDictionary;
		if( ToOop( methodDictionary ) != nil ) {
			SmallUinteger lastKeyIndex = static_cast<SmallUinteger>( methodDictionary->PointersSize() - ( ObjectHeaderSize + MethodDictionary::FixedSize + 1 ) );
			ASSERT( ( ( ( lastKeyIndex + 1 ) >> 1 ) << 1 ) == ( lastKeyIndex + 1 ) );
			SmallUinteger index = targetSelectorHash & lastKeyIndex;

			const MethodDictionary* dict = methodDictionary->m_location;

			const SymbolOte* nextSelector;
			while( ToOop( nextSelector = dict->m_selectors[ index ] ) != nil ) {
				if( nextSelector == targetSelector ) {
					// MethodDictionary is IdentityDictionary, which store values as an Array
					const ArrayOte* methodArray = dict->m_methods;
					assert( methodArray->m_oteClass == Pointers.ClassArray );
					MethodOte* methodPointer = FromOop<MethodOte*>( methodArray->m_location->m_elements[ index ] );
					assert( ObjectMemory::IsKindOf( methodPointer, Pointers.ClassCompiledMethod ) );
					return methodPointer;
				} else {
					// Inc and test is quicker than mod.
					if( ++index > lastKeyIndex ) {
						// Our IdentityDictionaries cannot wrap around more than once, as they
						// are guaranteed to contain empty slots.
						index = 0;
					}
				}
			}
		}
		currentClass = current->m_superclass;
	} while( ToOop( currentClass ) != nil );

	// We didn't find a method with matching selector
	return FromOop<MethodOte*>( nil );
}
