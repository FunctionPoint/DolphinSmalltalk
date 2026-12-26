#pragma once

// VirtualMachine.h: the VM, which loads an image, runs it and shuts down (VirtualMachine.cpp). DolphinApp creates the
// one VirtualMachine of the process; it owns the parts of the VM that have been made objects so far (the others are
// still static classes: Interpreter, ObjectMemory and the rest). Code that has no other way to reach them (the static
// classes, and Windows callbacks that pass no context) finds the VM with Current().

#include "FaultHandler.h"
#include "VmTimer.h"
#include "InputSampler.h"

#include <memory>
#include <string>
#include <vector>

// The parts with heavier headers are held by pointer, so that this header stays light
class FinalizationQueues;
class WindowBridge;
class CharacterMaps;
class AsyncEvents;
class CallIn;
class ImageFile;

class VirtualMachine
{
public:
	// arguments is the command line of the process, the program's name first,
	// which the image reads through the exports argc and wargv
	explicit VirtualMachine( std::vector<std::wstring> arguments );
	~VirtualMachine();
	VirtualMachine( const VirtualMachine& ) = delete;
	VirtualMachine& operator=( const VirtualMachine& ) = delete;

	// Load the image from its file, which must be open, and initialise the VM.
	// Answers false if that fails, after telling the user why. The file isn't
	// needed after that.
	bool Load( ImageFile& imageFile );

	// Initialise the VM with an empty object memory, in which KernelBuilder
	// makes the objects, for the image at imagePath (which needn't exist; its
	// errors file gets the crash reports). Answers false if that fails, after
	// telling the user why.
	bool StartEmpty( const std::wstring& imagePath );

	// Run the loaded image until it exits, and answer its exit code. arg is passed on to the image's startup.
	int Run( uintptr_t arg );

	// Run the kernel that KernelBuilder made and started, from the frame of
	// its first process, until it exits, and answer its exit code
	int RunKernel();

	// Shut down a VM that was started on a kernel, without running it
	void ShutDown();

	// The full path of the loaded image. It has no length limit: Dolphin.exe is long path aware.
	const std::wstring& ImagePath() const;

	// The command line, the program's name first
	const std::vector<std::wstring>& Arguments() const;

	// The arguments as an array of pointers to their strings, ended by a
	// nullptr, for the export wargv
	const wchar_t* const* ArgumentPointers() const;

	// The VM's parts
	FaultHandler& Faults();
	VmTimer& Timer();
	InputSampler& Sampler();
	FinalizationQueues& Finalization();
	WindowBridge& Windows();
	CharacterMaps& Characters();
	AsyncEvents& Events();
	CallIn& Calls();

	// The VM of this process. It must exist.
	static VirtualMachine& Current();

	// The VM of this process, or nullptr if there is none (yet, or any more)
	static VirtualMachine* Instance();

private:
	void InitInstance();
	void ExitInstance();
	int Run( bool isStartup, uintptr_t arg );
	void RunInterpreter( bool isStartup, uintptr_t arg );

	std::wstring m_imagePath;
	std::vector<std::wstring> m_arguments;
	std::vector<const wchar_t*> m_argumentPointers;
	FaultHandler m_faults;
	VmTimer m_timer;
	InputSampler m_sampler;
	std::unique_ptr<FinalizationQueues> m_finalization;
	std::unique_ptr<WindowBridge> m_windows;
	std::unique_ptr<CharacterMaps> m_characters;
	std::unique_ptr<AsyncEvents> m_events;
	std::unique_ptr<CallIn> m_calls;

	static VirtualMachine* s_current;
};
