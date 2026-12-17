#pragma once

// ImageLoader.h: loads the image from its file into the object memory
// (ImageLoader.cpp). The file holds the object table as it was when the image
// was saved, followed by the objects' bodies. The loader gives each object its
// memory and reads its body. An object keeps its place in the table, and so its
// Oop, so the references in the bodies are right as they are. An ImageLoader
// loads one image.

#include "ImageFile.h"
#include "OteTypes.h"

class ImageLoader
{
public:
	// The file must be open, at the start of its data
	explicit ImageLoader( ImageFile& imageFile );

	// Load the image. Answers false if that fails, after telling the user why.
	bool Load();

private:
	bool LoadObjectTable();

	// Load the permanent objects, the first ones in the object table, into the
	// constant space (ConstantSpace.cpp)
	bool LoadPermanentObjects();

	// Load the other objects, and link the free entries of the object table
	bool LoadObjects();

	// Give an object its memory
	static St::Object* Allocate( Ote* ote, size_t size );

	// Do what some classes of object need after loading the body
	static void FixObject( Ote* ote );

#ifdef _DEBUG
	// Check that the object's class and fields refer to entries in the table
	void CheckReferences( const Ote* ote ) const;
	void CheckOop( Oop oop ) const;
#endif

	// Make the processes ready to run in this session. That may release objects,
	// so it waits until all of them are loaded.
	void FixProcesses();

	ImageFile& m_file;
	const ImageHeader& m_header;
	// The processes that were loaded, for FixProcesses
	std::vector<ProcessOte*> m_processes;
};
