#pragma once

// DolphinApp.h - The Dolphin.exe application: finds the image to run, checks it and runs it on the VM, which is built
// into the executable. Created and started by wWinMain (main.cpp).

class DolphinApp
{
public:
	explicit DolphinApp( HINSTANCE hInstance );

	// The exit code when the image can't be started (the user has been told
	// why). Negative, so it can't be mistaken for an image's own exit code,
	// such as the number of failed tests.
	static constexpr int StartFailed = -1;

	// Run the image named on the command line, or else the default image (Dolphin.img, or Image\Dolphin.img), and
	// answer the exit code
	int Start();

private:
	const wchar_t* FindImageNameArg();

	HINSTANCE m_hInstance;
	std::wstring m_imageName;
};
