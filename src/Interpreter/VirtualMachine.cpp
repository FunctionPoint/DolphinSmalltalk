// VirtualMachine.cpp: the VM, which loads an image, runs it and shuts down (VirtualMachine.h)

#include "pch.h"
#include "Ist.h"

#include "Interpreter.h"
#include "VmException.h"
#include "VirtualMachine.h"
#include "CallIn.h"
#include "FinalizationQueues.h"
#include "WindowBridge.h"
#include "CharacterMaps.h"
#include "AsyncEvents.h"
#include "FatalExit.h"
#include "ImageFile.h"

VirtualMachine* VirtualMachine::s_current;

VirtualMachine::VirtualMachine( std::vector<std::wstring> arguments ) :
	m_arguments( std::move( arguments ) ),
	m_faults( *this ),
	m_finalization( std::make_unique<FinalizationQueues>() ),
	m_windows( std::make_unique<WindowBridge>() ),
	m_characters( std::make_unique<CharacterMaps>() ),
	m_events( std::make_unique<AsyncEvents>() ),
	m_calls( std::make_unique<CallIn>() )
{
	// One VM per process: the interpreter and object memory are still static
	assert( s_current == nullptr );
	s_current = this;

	// The strings don't move after this, as m_arguments isn't changed again
	m_argumentPointers.reserve( m_arguments.size() + 1 );
	for( const std::wstring& each : m_arguments )
		m_argumentPointers.push_back( each.c_str() );
	m_argumentPointers.push_back( nullptr );
}

VirtualMachine::~VirtualMachine()
{
	s_current = nullptr;
}

void VirtualMachine::ExitInstance()
{
	Interpreter::ShutDown();
	m_calls->DestroyVtable();
}

void VirtualMachine::RunInterpreter( bool isStartup, uintptr_t arg )
{
	// A loaded image is told that it starts; a kernel runs its first frame
	if( isStartup )
		Interpreter::SendStartup( m_imagePath.c_str(), arg );

	// Start the interpreter (should not return here)
	__try {
		Interpreter::Interpret();
	} __except( m_faults.IgnoreUnwindsFilter( GetExceptionInformation() ) ) {
		_ASSERTE( FALSE );
	}
}

void VirtualMachine::InitInstance()
{
	// Ensure that Dolphin has a message queue, or the box will not appear
	MSG dummy;
	::PeekMessage( &dummy, 0, 0, 0, PM_NOREMOVE | PM_NOYIELD );

	m_calls->InitializeVtable();
}

bool VirtualMachine::Load( ImageFile& imageFile )
{
	InitInstance();

	m_imagePath = imageFile.FileName();
	return Interpreter::Initialize( imageFile );
}

bool VirtualMachine::StartEmpty( const std::wstring& imagePath )
{
	InitInstance();
	m_imagePath = imagePath;
	return Interpreter::InitializeEmpty();
}

int VirtualMachine::Run( uintptr_t arg )
{
	return Run( true, arg );
}

int VirtualMachine::RunKernel()
{
	return Run( false, 0 );
}

void VirtualMachine::ShutDown()
{
	ExitInstance();
}

int VirtualMachine::Run( bool isStartup, uintptr_t arg )
{
	int exitCode = 0;
	EXCEPTION_RECORD exRec = { 0 };

	m_faults.Install();

	__try {
		RunInterpreter( isStartup, arg );
	} __except( m_faults.RunFilter( GetExceptionInformation(), exRec ) ) {
		m_faults.Restore();

		if( exRec.ExceptionCode == static_cast<DWORD>( VmExceptions::Exit ) )
			exitCode = static_cast<int>( exRec.ExceptionInformation[ 0 ] );
		else
			FatalExit::ReportException( exRec );
	}

	ExitInstance();

	return exitCode;
}

///////////////////////////////////////////////////////////////////////////////
// Properties

const std::wstring& VirtualMachine::ImagePath() const
{
	return m_imagePath;
}

const std::vector<std::wstring>& VirtualMachine::Arguments() const
{
	return m_arguments;
}

const wchar_t* const* VirtualMachine::ArgumentPointers() const
{
	return m_argumentPointers.data();
}

FaultHandler& VirtualMachine::Faults()
{
	return m_faults;
}

VmTimer& VirtualMachine::Timer()
{
	return m_timer;
}

InputSampler& VirtualMachine::Sampler()
{
	return m_sampler;
}

FinalizationQueues& VirtualMachine::Finalization()
{
	return *m_finalization;
}

WindowBridge& VirtualMachine::Windows()
{
	return *m_windows;
}

CharacterMaps& VirtualMachine::Characters()
{
	return *m_characters;
}

AsyncEvents& VirtualMachine::Events()
{
	return *m_events;
}

CallIn& VirtualMachine::Calls()
{
	return *m_calls;
}

VirtualMachine& VirtualMachine::Current()
{
	ASSERT( s_current != nullptr );
	return *s_current;
}

VirtualMachine* VirtualMachine::Instance()
{
	return s_current;
}
