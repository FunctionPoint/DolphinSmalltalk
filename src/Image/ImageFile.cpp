// ImageFile.cpp: class ImageFile (ImageFile.h), an image file mapped into memory
// for loading.

#include "pch.h"
#include "Ist.h"
#include "ImageFile.h"
#include "ErrorReport.h"
#include "RcVm.h"

#include <cstring>

ImageFile::~ImageFile()
{
	Close();
}

image_type_t ImageFile::EncodeImageType()
{
	image_type_t type;
	static_assert( sizeof( type ) == sizeof( IstImageHeader::Tag ) );
	std::memcpy( &type, IstImageHeader::Tag, sizeof( type ) );
	return type;
}

bool ImageFile::Open( const wchar_t* imageFileName )
{
	m_fileName = imageFileName;
	if( !Map() ) {
		Close();
		ErrorReport::Report( IDP_OPEN_IMAGE_FAILURE, imageFileName );
		return false;
	}
	if( !CheckFormat() ) {
		Close();
		return false;
	}
	return true;
}

bool ImageFile::Map()
{
	// Open the image file. Others may read it, but not write it while it is
	// mapped, since the VM loads the image from the mapped bytes.
	m_hFile = CreateFileW(
		m_fileName.c_str(),
		GENERIC_READ,
		FILE_SHARE_READ,
		NULL,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN,
		NULL );
	if( m_hFile == INVALID_HANDLE_VALUE ) {
		m_hFile = 0;
		return false;
	}

	LARGE_INTEGER fileSize;
	if( !GetFileSizeEx( m_hFile, &fileSize ) )
		return false;
	// The image must hold at least the type tag and the header
	if( static_cast<uint64_t>( fileSize.QuadPart ) < sizeof( IstImageHeader ) )
		return false;
	m_size = static_cast<size_t>( fileSize.QuadPart );

	// Create a mapping onto it
	m_hMapping = CreateFileMapping( m_hFile, NULL, PAGE_READONLY, 0, 0, NULL );
	if( m_hMapping == NULL )
		return false;

	// Create a view onto the map
	m_pData = static_cast<const uint8_t*>( MapViewOfFile( m_hMapping, FILE_MAP_READ, 0, 0, 0 ) );
	if( m_pData == nullptr )
		return false;

	// The image's data follows the type tag and header
	m_position = sizeof( IstImageHeader );
	return true;
}

bool ImageFile::CheckFormat() const
{
	const wchar_t* imageFileName = m_fileName.c_str();

	if( Type() != EncodeImageType() ) {
		// The message shows the first four bytes as the type
		ErrorReport::Report( IDP_INVALID_IMAGE_TYPE, imageFileName, reinterpret_cast<const char*>( m_pData ) );
		return false;
	}

	// Was it saved by this version of the VM?
	const ImageHeader* pHeader = Header();
	VS_FIXEDFILEINFO vi = {};
	ModuleInfo::VmVersion( vi );
	if( pHeader->versionMs != vi.dwProductVersionMS ) {
		// version mismatch; this image file is probably invalid
		int resp = ErrorReport::ShowMessage(
			IDP_VERSION_MISMATCH,
			MB_YESNO | MB_ICONWARNING,
			HIWORD( pHeader->versionMs ),
			LOWORD( pHeader->versionMs ),
			HIWORD( pHeader->versionLs ),
			LOWORD( pHeader->versionLs ),
			HIWORD( vi.dwProductVersionMS ),
			LOWORD( vi.dwProductVersionMS ),
			HIWORD( vi.dwProductVersionLS ),
			LOWORD( vi.dwProductVersionLS ),
			imageFileName );
		if( resp != IDYES )
			return false;
	}

	return true;
}

void ImageFile::Close()
{
	if( m_pData ) {
		UnmapViewOfFile( m_pData );
		m_pData = nullptr;
	}
	if( m_hMapping ) {
		CloseHandle( m_hMapping );
		m_hMapping = 0;
	}
	if( m_hFile ) {
		CloseHandle( m_hFile );
		m_hFile = 0;
	}
	m_size = 0;
	m_position = 0;
}

bool ImageFile::Read( void* out, size_t count )
{
	if( count > m_size - m_position ) {
		ErrorReport::Report( IDP_IMAGE_FILE_TRUNCATED );
		return false;
	}
	std::memcpy( out, m_pData + m_position, count );
	m_position += count;
	return true;
}

const std::wstring& ImageFile::FileName() const
{
	return m_fileName;
}

image_type_t ImageFile::Type() const
{
	return reinterpret_cast<const IstImageHeader*>( m_pData )->imageType;
}

const ImageHeader* ImageFile::Header() const
{
	return &reinterpret_cast<const IstImageHeader*>( m_pData )->header;
}

size_t ImageFile::Position() const
{
	return m_position;
}
