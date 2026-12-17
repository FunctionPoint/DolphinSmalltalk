#pragma once

// ImageFile: a Dolphin image file, mapped read-only into memory, from which the
// VM loads the image (ImageLoader). The file starts with its type tag
// (IstImageHeader::Tag) and its ImageHeader (together an IstImageHeader),
// followed by the image's data, which Read reads from start to end.
//
// Open checks by the type tag that the file holds an image this VM can load,
// and reports to the user if it doesn't. If the image was saved by another
// version of the VM, it asks whether to load it anyway. While the file is
// open, other processes may read it but not write it. The mapping lasts until
// Close, which the destructor also calls.

#include "ImageHeader.h"

#include <string>

class ImageFile
{
public:
	ImageFile() = default;
	ImageFile( const ImageFile& ) = delete;
	ImageFile& operator=( const ImageFile& ) = delete;
	~ImageFile();

	// Open and map the file, and check its format. Answers false, with the
	// file closed, if it can't be opened or the VM can't (or shouldn't) load
	// it.
	bool Open( const wchar_t* imageFileName );
	void Close();

	// Copy the next count bytes of the image's data to out. If fewer are left,
	// copies nothing, reports to the user that the file is truncated and
	// answers false.
	bool Read( void* out, size_t count );

	const std::wstring& FileName() const;
	const ImageHeader* Header() const;

	// The offset in the file of the next byte to read
	size_t Position() const;

private:
	// The type tag of a Dolphin image file (IstImageHeader::Tag) read as an
	// image_type_t, as Type reads the file's first four bytes
	static image_type_t EncodeImageType();

	// Open and map the file. Answers false if it can't be opened, mapped or
	// viewed, is too large for the address space, or is too small to hold the
	// type tag and header.
	bool Map();

	// Check the type tag and version, reporting any problem
	bool CheckFormat() const;

	image_type_t Type() const;

	std::wstring m_fileName;
	HANDLE m_hFile = 0;
	HANDLE m_hMapping = 0;
	const uint8_t* m_pData = nullptr; // The whole file
	size_t m_size = 0;
	size_t m_position = 0;
};
