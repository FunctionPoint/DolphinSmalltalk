/******************************************************************************

	File: StContext.cpp

	Description:

	The implementation of class Context (StContext.h).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "OtePools.h"
#include "StContext.h"

using namespace St;

// A new Context for a method or block with tempCount environment temporaries,
// whose outer environment is oopOuter (a SmallInteger frame pointer for a
// method context). Kept out of line, so that the interpreter's activation code
// stays small.
__declspec( noinline ) ContextOte* Context::New( size_t tempCount, Oop oopOuter )
{
	ContextOte* newContext;

#ifdef _DEBUG
	{
		if( IsIntegerObject( oopOuter ) ) {
		} else {
			const Ote* oteOuter = FromOop<const Ote*>( oopOuter );
			if( oteOuter->m_oteClass == Pointers.ClassContext ) {
				const Context* context = static_cast<Context*>( oteOuter->m_location );
				if( context->IsBlockContext() )
					assert( context->m_block->m_oteClass == Pointers.ClassBlockClosure );
				else
					assert( context->m_block->IsNil() );
			} else
				assert( oteOuter->IsNil() );
		}
	}
#endif

	Context* pContext;

	if( tempCount <= MaxEnvironmentTemps ) {
		// Can allocate from pool of contexts

		newContext = reinterpret_cast<ContextOte*>( OtePools::Contexts().NewPointerObject(
			Pointers.ClassContext, FixedSize + MaxEnvironmentTemps, Spaces::Contexts ) );
		pContext = newContext->m_location;

		const Oop nil = Oop( Pointers.Nil ); // Loop invariant
		pContext->m_block = reinterpret_cast<BlockOte*>( Pointers.Nil.get() );

		// Nil out the old frame up to the required number of temps
		const auto loopEnd = tempCount;
		for( auto i = 0u; i < loopEnd; i++ )
			pContext->m_tempFrame[ i ] = nil;

		newContext->SetSize( SizeOfPointers( FixedSize + tempCount ) );
	} else {
		// Too large for context pool, so allocate as if a normal object
		newContext = reinterpret_cast<ContextOte*>( ObjectMemory::NewPointerObject( Pointers.ClassContext, FixedSize + tempCount ) );
		pContext = newContext->m_location;
	}

	pContext->m_frame = oopOuter;
	ObjectMemory::CountUp( oopOuter );

	return newContext;
}

BOOL Context::IsBlockContext() const
{
	return !IsIntegerObject( m_frame );
}
