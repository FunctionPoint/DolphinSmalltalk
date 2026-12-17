#pragma once

// ImageFileWriter: writes an image file, the counterpart of ImageFile. Call
// Open, WriteHeader, Write for the image's data and then Commit
// (ImageSaver does).
//
// With a backup, the image is written to a temporary file next to the image
// file, which Commit gives the image file's name after renaming the old image
// file to <name>.bak. If the save fails before or in Commit, the old image file
// is still there and the destructor deletes the temporary file. Without a
// backup, the image file itself is overwritten, and a failed save leaves it
// incomplete.

#include "ImageHeader.h"

#include <cstdio>
#include <filesystem>
#include <memory>
#include <vector>

class ImageFileWriter
{
public:
	ImageFileWriter() = default;
	ImageFileWriter( const ImageFileWriter& ) = delete;
	ImageFileWriter& operator=( const ImageFileWriter& ) = delete;
	~ImageFileWriter();

	// Create the file to write. Answers false if that fails.
	bool Open( const wchar_t* imageFileName, bool backup );

	// Write the type tag and the header, which come before the image's data
	bool WriteHeader( const ImageHeader& header );

	// Write count bytes. Answers whether they were all written.
	bool Write( const void* bytes, size_t count );

	// Finish the file: write what is still buffered, close the file and, with a
	// backup, put it in the place of the old image file. Answers whether the
	// image file is complete and in its place.
	bool Commit();

private:
	using File = std::unique_ptr<FILE, decltype( &std::fclose )>;

	// Create a file for writing only, which no other process can open while it
	// is. flags says what to do if it exists (_O_EXCL or _O_TRUNC). Answers 0,
	// or the errno code if that fails.
	int Create( const std::filesystem::path& fileName, int flags );

	// Create a temporary file next to the image file, with a new name. Answers
	// 0, or the errno code if that fails.
	int CreateTemporary();

	// Rename the old image file to <name>.bak and the temporary file to the
	// image file's name
	bool ReplaceImageFile();

	std::filesystem::path m_fileName;
	std::filesystem::path m_tempName; // Empty if there is no temporary file
	std::vector<char> m_buffer;		  // Must outlive m_file, which writes through it
	File m_file{ nullptr, &std::fclose };
};
