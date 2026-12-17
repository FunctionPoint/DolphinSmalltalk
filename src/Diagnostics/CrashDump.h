#pragma once

// CrashDump.h: the VM's crash and status reports (CrashDump.cpp). A crash
// report describes an exception: where it happened, the CPU's registers,
// memory use, and the interpreter's context, stack trace and stack (which
// Diagnostics supplies). A status report is the interpreter's part only,
// headed by a message. Reports go to a log file, by default the image's
// .ERRORS file (appended to, as UTF-8), or to the trace stream.
//
// Static: crash reports are written before the VM exists and after it has
// gone, as well as while it runs.

#include <string>

class VirtualMemoryStats;

class CrashDump
{
public:
	// A depth that means all of the frames (or stack slots)
	static constexpr size_t AllFrames = static_cast<size_t>( -1 );

	// Append a crash report for an exception to the .ERRORS file of the image
	// at imagePath (or, if null, of the running VM's image)
	static void Write( EXCEPTION_POINTERS* pExceptionInfo, const wchar_t* imagePath );

	// Append a status report headed by msg to the log file at path (or, if
	// null or empty, the running image's .ERRORS file): the top stackDepth
	// slots of the stack and walkbackDepth frames of the stack trace
	static void WriteStatus( const wchar_t* msg, const wchar_t* path, size_t stackDepth, size_t walkbackDepth );

	// Write a status report to the trace stream, headed by a message
	// formatted like printf: the interpreter's context and the whole stack
	// trace, without the stack slots. Safe to call in an exception handler:
	// an access violation while writing it ends the report early.
	static void TraceStatus( const wchar_t* format, ... );

	// Have the run's exception filter append a crash report, headed by a
	// message formatted like printf, to the image's .ERRORS file. Raises the
	// VM's DumpStatus exception, which the filter continues from, so the
	// caller then carries on.
	static void Request( const wchar_t* format, ... );

	// The full path of the file the last report was written to, however long
	// (Dolphin.exe is long path aware)
	static const std::wstring& LogPath();

private:
	static void WriteReport( EXCEPTION_POINTERS* pExceptionInfo, std::wostream& stream, size_t stackDepth, size_t walkbackDepth );
	static void WriteStatusOn( const wchar_t* msg, std::wostream& stream, size_t stackDepth, size_t walkbackDepth );

	// TraceStatus's report, with the access violations caught (the caller
	// holds the trace stream's lock)
	static void TraceStatusGuarded( const wchar_t* msg );

	// Open the log file at logPath (or, if null or empty, the .ERRORS file of
	// the image at imagePath) in fileStream. Answers the stream to write to:
	// fileStream, or the trace stream if the file can't be opened.
	static std::wostream& OpenLog( const wchar_t* logPath, const wchar_t* imagePath, std::wofstream& fileStream );

	static void WriteHeaderLine( std::wostream& stream, const wchar_t* text );
	static void WriteContext( std::wostream& stream, const CONTEXT& context );
	static void WriteMemoryStats( std::wostream& stream, const VirtualMemoryStats& stats );

	static std::wstring s_logPath;
};
