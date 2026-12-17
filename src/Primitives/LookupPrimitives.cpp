/******************************************************************************

	File: LookupPrimitives.cpp

	Description:

	The primitives of the method lookup and its cache (class LookupPrimitives).

******************************************************************************/

#include "pch.h"
#include "Ist.h"

#include "ObjectMemory.h"
#include "LookupPrimitives.h"
#include "Interpreter.h"
#include "MethodCache.h"

// Primitive to duplicate the VM's method lookup. Useful for fast #respondsTo:/
// #canUnderstand:. Uses, but does not update, the method cache.
Oop* LookupPrimitives::LookupMethod( Oop* const sp, primargcount_t )
{
	Oop arg = *sp;
	BehaviorOte* receiver = FromOop<BehaviorOte*>( *( sp - 1 ) );
	if( !IsIntegerObject( arg ) ) {
		*( sp - 1 ) = ToOop( Interpreter::LookupMethod( receiver, FromOop<SymbolOte*>( arg ) ) );
		return sp - 1;
	} else
		return Primitive::Failure( _PrimitiveFailureCode::InvalidParameter1 );
}

// Clearing down the method cache is a very fast operation, so there is nothing
// to be gained at the moment from doing it more selectively (except that
// method lookups must be recached, so every time a method is installed, the
// system starts from scratch again).
// A more selective approach would require clearing down all entries that match
// a certain selector for a specified class and all its subclasses, because of the
// caching of inherited methods. Removing all entries for a specific method is
// not sufficient since this would not cater for the addition of methods when
// these override
Oop* LookupPrimitives::FlushCache( Oop* const sp, primargcount_t )
{
	MethodCache::Flush();
	return sp;
}
