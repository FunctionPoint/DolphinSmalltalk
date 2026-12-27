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

// Read the product from the sources in the installation folder root: the
// folders, separated by |, which no path can hold, and without the folders
// called Tests if skipsTests. Answers what ProductObjects::New describes.
extern "C" Oop ReadProduct( const wchar_t* root, const wchar_t* folders, BOOL skipsTests )
{
	ProductSources sources;
	sources.skipsTests = skipsTests != FALSE;
	std::wstring_view rest( folders );
	for( ;; ) {
		const size_t end = rest.find( L'|' );
		const std::wstring_view folder = rest.substr( 0, end );
		if( !folder.empty() )
			sources.folders.emplace_back( folder );
		if( end == std::wstring_view::npos )
			break;
		rest.remove_prefix( end + 1 );
	}
	ReadErrors errors;
	ProductDescription product;
	ProductReader reader( root, sources, errors );
	reader.Read( product );
	return ToOop( ProductObjects::New( product, errors ) );
}
