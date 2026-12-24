#pragma once

// ProductObjects.h: the product, as ProductReader reads it, in the form of
// Smalltalk objects for the image's ProductBuilder (ProductObjects.cpp)

#include "OteTypes.h"
#include "ProductDescription.h"
#include "ReadErrors.h"

#include <string>
#include <vector>

class ProductObjects
{
public:
	// An Array of two: an Array of the error messages, and an Array of the
	// packages in the order in which they load. ProductObjects.cpp describes
	// their form.
	static ArrayOte* New( const ProductDescription& product, const ReadErrors& errors );

private:
	static ArrayOte* NewPackage( const PackageDescription& package );
	static ArrayOte* NewClass( const ClassDefinition& definition );
	static ArrayOte* NewMethod( const MethodSource& method );
	static ArrayOte* NewPool( const PoolDefinition& pool );
	static ArrayOte* NewStrings( const std::vector<std::string>& strings );
	static ArrayOte* NewChunkStrings( const std::vector<std::string>& strings );
	template <class T, class F> static ArrayOte* NewArray( const std::vector<T>& elements, F newElement );
	static Oop NewString( const std::string& text );
	static Oop NewChunkString( const std::string& text );
	static Oop NewStringOrNil( const std::string& text );
	static Oop NewBoolean( bool value );
	static void Put( ArrayOte* array, size_t index, Oop value );
	template <class T> static void Put( ArrayOte* array, size_t index, TypedOte<T>* value );
	static std::string Join( const std::vector<std::string>& names );
};
