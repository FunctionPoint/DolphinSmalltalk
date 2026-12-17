#pragma once

// ObjectQueries.h: searches through all the objects in the object memory, for
// the primitives and the Debug reference count check (ObjectQueries.cpp). Each
// answers a new Array, with a reference count of zero that the caller must
// add to the ZeroCountTable or deallocate. A static class.

#include "OteTypes.h"

class ObjectQueries
{
public:
	static ArrayOte* InstancesOf( const BehaviorOte* classPointer );
	// The instances of the class and of its subclasses
	static ArrayOte* SubinstancesOf( const BehaviorOte* classPointer );

	// The objects that refer to the object (which may be a SmallInteger), as
	// their class or in a field. Weak references are optional.
	static ArrayOte* ReferencesTo( Oop object, bool includeWeakRefs );

	// For each class in the Array, or for every class with instances if it is
	// nil, three elements: the class, the number of its instances and the bytes
	// they take, including their object table entries
	static ArrayOte* InstanceCounts( ArrayOte* oteClasses );
};
