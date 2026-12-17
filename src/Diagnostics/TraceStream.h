#pragma once

// TraceStream.h: the VM's trace stream (TraceStream.cpp), a wide output
// stream whose text goes to the debugger output (OutputDebugStringW). Trace()
// answers the VM's one trace stream (Environment.h). Lock it with tracelock
// while writing a report, so that other threads' output doesn't get mixed
// into it.

#include <mutex>
#include <ostream>
#include <streambuf>

// The buffer of a tracestream: its text goes to the debugger output whenever
// the buffer is full or the stream is flushed
class tracestreambuf : public std::wstreambuf
{
public:
	tracestreambuf();
	~tracestreambuf() override;

protected:
	int_type overflow( int_type ch ) override;
	int sync() override;

private:
	// Write the buffer's text to the debugger output and empty the buffer
	int OutputBuffer();

	static constexpr size_t BufferSize = 255;

	// One more character for the null terminator
	wchar_t m_buffer[ BufferSize + 1 ];
};

class tracestream : public std::wostream
{
public:
	tracestream();
	tracestream( const tracestream& ) = delete;
	tracestream& operator=( const tracestream& ) = delete;

	tracestreambuf* rdbuf();

	// BasicLockable, so that std::lock_guard can lock the stream (tracelock).
	// The mutex is recursive: a thread that holds the stream may lock it
	// again.
	void lock();
	void unlock();

private:
	std::recursive_mutex m_mutex;
	tracestreambuf m_buf;
};

typedef std::lock_guard<tracestream> tracelock;
