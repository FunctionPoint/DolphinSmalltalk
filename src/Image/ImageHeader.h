#pragma once

// ImageHeader.h: the start of an image file: its type tag and the ImageHeader,
// together an IstImageHeader. ImageFileWriter writes them, and ImageFile checks
// them.

typedef uint32_t image_type_t;

struct ImageHeader {
	uint32_t versionMs;		  // Version of the VM that wrote the image, the most significant half
	uint32_t versionLs;		  // Version of the image, which the development system increments
	uint32_t nTableSize;	  // Number of object table entries written
	uint32_t nGlobalPointers; // Number of "global" pointers
	uint32_t nNextIdHash;	  // The next identity hash value when image was saved
	uint32_t nMaxTableSize;	  // The maximum size of OT table required by this image
};

// The start of an image file: its type tag, then its header
struct IstImageHeader {
	// The type tag of a Dolphin image file, which the save writes as the file's
	// first four bytes (the null included). Change it when the format of the
	// file changes, so that a VM never loads an image it can't read.
	static constexpr char Tag[ 4 ] = "IS3";

	image_type_t imageType; // Tag
	ImageHeader header;
};
static_assert( sizeof( ImageHeader ) == 24, "The image file's header" );
static_assert( sizeof( IstImageHeader ) == sizeof( IstImageHeader::Tag ) + sizeof( ImageHeader ) );
