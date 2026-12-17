#pragma once

// ImageSaver.h: saves the object memory to an image file, which ImageLoader can
// load (ImageSaver.cpp). The object table is written as it is, followed by the
// objects' bodies. An ImageSaver saves the image once.

#include "ImageFileWriter.h"
#include "PrimitiveFailureCode.h"

class ImageSaver
{
public:
	// Save the image to the file, keeping the old file as <name>.bak if backup
	// is true. maxObjects is the size that the object table may grow to once
	// the image is loaded again; 0 means the present maximum. Answers NoError,
	// or why the save failed.
	_PrimitiveFailureCode Save( const wchar_t* fileName, bool backup, size_t maxObjects );

private:
	void FillInHeader( size_t maxObjects );

	// Write the header, the object table and the objects
	bool Write();
	bool WriteObjectTable();
	bool WriteObjects();

	// The number of entries in the object table up to the last one in use
	static size_t UsedTableSize();

	ImageFileWriter m_file;
	ImageHeader m_header{};
};
