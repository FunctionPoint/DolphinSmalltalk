// BootstrapExports.cpp: the export through which the image reads the sources
// of the product (ReadProduct, Vm.def)
//
// The image's ProductBuilder builds the product from what it answers. It is in
// a file of its own, apart from the image's other exports (ImageExports.cpp),
// so that only this one depends on the reader of the sources.

#include "pch.h"
#include "Ist.h"

#include "Ote.h"
#include "ProductObjects.h"
#include "ProductReader.h"

// Read the product from the sources in the installation folder root. Answers
// what ProductObjects::New describes.
extern "C" Oop ReadProduct( const wchar_t* root )
{
	ReadErrors errors;
	ProductDescription product;
	ProductReader reader( root, errors );
	reader.Read( product );
	return ToOop( ProductObjects::New( product, errors ) );
}
