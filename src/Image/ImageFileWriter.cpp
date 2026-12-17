// ImageFileWriter.cpp: class ImageFileWriter (ImageFileWriter.h), which writes an
// image file.

#include "pch.h"
#include "Ist.h"
#include "ImageFileWriter.h"

#include <fcntl.h>
#include <io.h>
#include <share.h>
#include <sys/stat.h>

// The file is written through a buffer of this size, and larger blocks are split
// into chunks of it: Windows copies a chunk of up to some megabytes to its file
// cache, but writes the whole object table of a large image straight to the
// disk, which takes about ten times as long.
constexpr size_t SaveBufferSize = 1024 * 1024;

ImageFileWriter::~ImageFileWriter()
{
	m_file.reset();
	if( !m_tempName.empty() ) {
		std::error_code error;
		std::filesystem::remove( m_tempName, error );
	}
}

bool ImageFileWriter::Open( const wchar_t* imageFileName, bool backup )
{
	m_fileName = imageFileName;
	int err = backup ? CreateTemporary() : Create( m_fileName, _O_TRUNC );
	if( err != 0 ) {
		TRACE( L"Failed to open image file '%s' for save: error %d\n", imageFileName, err );
		return false;
	}
	return true;
}

int ImageFileWriter::Create( const std::filesystem::path& fileName, int flags )
{
	int fd;
	int err = ::_wsopen_s( &fd, fileName.c_str(), _O_WRONLY | _O_BINARY | _O_CREAT | _O_SEQUENTIAL | flags, _SH_DENYRW, _S_IWRITE | _S_IREAD );
	if( err != 0 )
		return err;

	// Closing the file also closes fd
	m_file.reset( ::_fdopen( fd, "wb" ) );
	if( !m_file ) {
		err = errno;
		::_close( fd );
		return err;
	}
	m_buffer.resize( SaveBufferSize );
	std::setvbuf( m_file.get(), m_buffer.data(), _IOFBF, m_buffer.size() );
	return 0;
}

int ImageFileWriter::CreateTemporary()
{
	// <name>.<process id>.<n>.tmp, with the first n for which there is no such
	// file yet (_O_EXCL fails if there is)
	std::filesystem::path stem = m_fileName;
	stem.replace_extension();
	const std::wstring tempBase = stem.wstring() + L"." + std::to_wstring( ::GetCurrentProcessId() ) + L".";

	int err = EEXIST;
	for( unsigned attempt = 0; err == EEXIST && attempt < 100; attempt++ ) {
		std::filesystem::path tempName = tempBase + std::to_wstring( attempt ) + L".tmp";
		err = Create( tempName, _O_EXCL );
		if( err == 0 )
			m_tempName = tempName;
	}
	return err;
}

bool ImageFileWriter::WriteHeader( const ImageHeader& header )
{
	return Write( IstImageHeader::Tag, sizeof( IstImageHeader::Tag ) ) && Write( &header, sizeof( header ) );
}

bool ImageFileWriter::Write( const void* bytes, size_t count )
{
	const char* next = static_cast<const char*>( bytes );
	while( count > 0 ) {
		const size_t chunk = min( count, SaveBufferSize );
		if( std::fwrite( next, 1, chunk, m_file.get() ) != chunk )
			return false;
		next += chunk;
		count -= chunk;
	}
	return true;
}

bool ImageFileWriter::Commit()
{
	// An error in an earlier write counts, even if its answer was ignored
	const bool written = std::fflush( m_file.get() ) == 0 && !std::ferror( m_file.get() );
	const bool closed = std::fclose( m_file.release() ) == 0;
	if( !written || !closed )
		return false;

	return m_tempName.empty() || ReplaceImageFile();
}

bool ImageFileWriter::ReplaceImageFile()
{
	std::filesystem::path backupName = m_fileName;
	backupName.replace_extension( L".bak" );

	// rename replaces an existing file, so an older backup stays until there is
	// a new one
	std::error_code error;
	std::filesystem::rename( m_fileName, backupName, error );
	const bool backedUp = !error;
	// There may be no old image file
	if( error && error != std::errc::no_such_file_or_directory )
		return false;

	std::filesystem::rename( m_tempName, m_fileName, error );
	if( error ) {
		// Put the old image file back
		if( backedUp )
			std::filesystem::rename( backupName, m_fileName, error );
		return false;
	}

	m_tempName.clear();
	return true;
}
