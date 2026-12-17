// TraceStream.cpp: the VM's trace stream, Trace(), and the trace functions
// behind TRACE (TraceStream.h, Environment.h)

#include "pch.h"
#include "Ist.h"

#include "ErrorReport.h"

tracestreambuf::tracestreambuf()
{
	setp( m_buffer, m_buffer + BufferSize );
}

tracestreambuf::~tracestreambuf()
{
	// Write what is still in the buffer
	OutputBuffer();
}

tracestreambuf::int_type tracestreambuf::overflow( int_type ch )
{
	if( OutputBuffer() < 0 )
		return traits_type::eof();
	if( !traits_type::eq_int_type( traits_type::eof(), ch ) )
		return sputc( traits_type::to_char_type( ch ) );
	return traits_type::not_eof( ch );
}

int tracestreambuf::sync()
{
	return OutputBuffer();
}

int tracestreambuf::OutputBuffer()
{
	wchar_t* start = pbase();
	int count = static_cast<int>( pptr() - start );
	if( count != 0 ) {
		start[ count ] = L'\0';
		::OutputDebugStringW( start );
	}

	// Empty the put area
	pbump( -count );
	return 0;
}

tracestream::tracestream() :
	std::wostream( &m_buf )
{
}

tracestreambuf* tracestream::rdbuf()
{
	return &m_buf;
}

void tracestream::lock()
{
	m_mutex.lock();
}

void tracestream::unlock()
{
	m_mutex.unlock();
}

tracestream& Trace()
{
	static tracestream stream;
	return stream;
}

// printf-style debug output (the TRACE macro), straight to the debugger
// output. Each call formats into a buffer of its own, so it is safe on any
// thread.
static void TraceFormattedArgs( const wchar_t* szFormat, va_list args )
{
	wchar_t buffer[ 1024 ];
	::vswprintf_s( buffer, std::size( buffer ), szFormat, args );
	::OutputDebugStringW( buffer );
}

void TraceFormatted( const wchar_t* szFormat, ... )
{
	va_list args;
	va_start( args, szFormat );
	TraceFormattedArgs( szFormat, args );
	va_end( args );
}

// The format is the VM's string resource nPrompt
void TraceFormatted( int nPrompt, ... )
{
	va_list args;
	va_start( args, nPrompt );
	std::wstring message = ErrorReport::Format( nPrompt, args );
	va_end( args );
	::OutputDebugStringW( message.c_str() );
}
