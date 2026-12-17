@ECHO OFF
REM Check that everything needed to build the Dolphin VM and boot a new image is installed.
REM   Prerequisites.cmd
REM Reports every item that is missing, with how to install it, and changes nothing on the machine.
REM The exit code is 0 if everything that is required was found, and 1 if anything is missing.
REM What each item is for, and how to install it, is in doc\Prerequisites.md; keep the two in step.
REM Install.cmd runs this script and looks for the names after [MISSING], so change them there too.
SETLOCAL EnableExtensions EnableDelayedExpansion

SET "missing=0"
SET "x86Files=%ProgramFiles(x86)%"
SET "vswhere=%x86Files%\Microsoft Visual Studio\Installer\vswhere.exe"
SET vs18=-products Microsoft.VisualStudio.Product.BuildTools -version "[18.0,19.0)" -latest
SET "vcTools=Microsoft.VisualStudio.Component.VC.Tools.x86.x64"
SET "vcAtl=Microsoft.VisualStudio.Component.VC.ATL"
SET "vsPath="
SET "toolset="
SET "toolsMinor="
SET "sdk="

ECHO Checking the prerequisites of Dolphin Smalltalk...
ECHO.

REM --- Windows: 64-bit, and version 1903 or later, which has the icu.dll that the VM forwards to
SET "build=0"
FOR /F "tokens=3" %%B IN ('REG QUERY "HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion" /v CurrentBuildNumber 2^>NUL ^| FIND "CurrentBuildNumber"') DO SET "build=%%B"
IF NOT DEFINED x86Files (
	CALL :Missing "64-bit Windows" "Dolphin is a 64-bit program."
) ELSE IF !build! LSS 18362 (
	CALL :Missing "Windows 11, or Windows 10 version 1903 or later" "This is build !build!."
) ELSE CALL :Found "64-bit Windows" "build !build!"

REM --- The Build Tools for Visual Studio 2026. Visual Studio itself doesn't count: Dolphin is never built with its
REM compiler here, so that it can be uninstalled. Prefer an installation that has all the components.
IF EXIST "!vswhere!" (
	FOR /F "usebackq delims=" %%P IN (`CALL "!vswhere!" !vs18! -requires %vcTools% %vcAtl% -property installationPath`) DO SET "vsPath=%%P"
	IF NOT DEFINED vsPath FOR /F "usebackq delims=" %%P IN (`CALL "!vswhere!" !vs18! -requires %vcTools% -property installationPath`) DO SET "vsPath=%%P"
	IF NOT DEFINED vsPath FOR /F "usebackq delims=" %%P IN (`CALL "!vswhere!" !vs18! -property installationPath`) DO SET "vsPath=%%P"
)
IF NOT DEFINED vsPath (
	CALL :Missing "Build Tools for Visual Studio 2026" "Run Install.cmd, or use the winget command in doc\Prerequisites.md."
	GOTO :Sdk
)
CALL :Found "Build Tools for Visual Studio 2026" "!vsPath!"

SET "msbuild=!vsPath!\MSBuild\Current\Bin\MSBuild.exe"
IF EXIST "!msbuild!" (
	CALL :Found "MSBuild" "!msbuild!"
) ELSE CALL :Missing "MSBuild" "Add the workload Desktop development with C++ in the Visual Studio Installer."

REM --- The C++ compiler and assembler of toolset v145, and ATL for that same version
SET "versionFile=!vsPath!\VC\Auxiliary\Build\Microsoft.VCToolsVersion.v145.default.txt"
IF EXIST "!versionFile!" FOR /F "usebackq tokens=1" %%V IN ("!versionFile!") DO SET "toolset=%%V"
SET "toolsDir=!vsPath!\VC\Tools\MSVC\!toolset!"
SET "toolsOk=1"
IF NOT DEFINED toolset SET "toolsOk="
IF NOT EXIST "!toolsDir!\bin\Hostx64\x64\cl.exe" SET "toolsOk="
IF NOT EXIST "!toolsDir!\bin\Hostx64\x64\ml64.exe" SET "toolsOk="
IF NOT EXIST "!toolsDir!\lib\x64\msvcprt.lib" SET "toolsOk="
IF DEFINED toolsOk (
	FOR /F "tokens=2 delims=." %%M IN ("!toolset!") DO SET "toolsMinor=%%M"
	CALL :Found "MSVC x64 build tools (toolset v145)" "!toolset!"
) ELSE CALL :Missing "MSVC x64 build tools (toolset v145)" "Add the component %vcTools%."

SET "atlOk="
IF DEFINED toolset IF EXIST "!toolsDir!\atlmfc\include\atlbase.h" IF EXIST "!toolsDir!\atlmfc\lib\x64\atls.lib" SET "atlOk=1"
IF DEFINED atlOk (
	CALL :Found "C++ ATL for x64/x86" "!toolset!"
) ELSE CALL :Missing "C++ ATL for x64/x86" "Add the component %vcAtl%."

:Sdk
REM --- The Windows SDK: headers, libraries and the resource, message and interface compilers.
REM The projects use the newest one installed; FOR /D lists them in order, so the last match is that one.
SET "kits="
FOR /F "tokens=2,*" %%A IN ('REG QUERY "HKLM\SOFTWARE\Microsoft\Windows Kits\Installed Roots" /v KitsRoot10 /reg:32 2^>NUL ^| FIND "KitsRoot10"') DO SET "kits=%%B"
IF DEFINED kits FOR /D %%D IN ("!kits!Include\10.*") DO (
	IF EXIST "%%D\um\windows.h" IF EXIST "%%D\um\icu.h" IF EXIST "%%D\ucrt\stdio.h" (
		IF EXIST "!kits!Lib\%%~nxD\um\x64\kernel32.lib" IF EXIST "!kits!bin\%%~nxD\x64\rc.exe" IF EXIST "!kits!bin\%%~nxD\x64\mc.exe" IF EXIST "!kits!bin\%%~nxD\x64\midl.exe" SET "sdk=%%~nxD"
	)
)
IF DEFINED sdk (
	CALL :Found "Windows SDK" "!sdk!"
) ELSE CALL :Missing "Windows SDK" "Add the component Microsoft.VisualStudio.Component.Windows11SDK.26100."

REM --- The C++ runtime DLLs, which Dolphin.exe loads. They must be at least as new as the compiler.
SET "runtimeMinor="
FOR /F "tokens=3" %%R IN ('REG QUERY "HKLM\SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64" /v Minor /reg:32 2^>NUL ^| FIND "Minor"') DO SET /A "runtimeMinor=%%R"
SET "runtimeOk=1"
IF NOT DEFINED runtimeMinor SET "runtimeOk="
IF DEFINED runtimeOk IF !runtimeMinor! LSS 50 SET "runtimeOk="
IF DEFINED runtimeOk IF DEFINED toolsMinor IF !runtimeMinor! LSS !toolsMinor! SET "runtimeOk="
FOR %%F IN (msvcp140 msvcp140_atomic_wait concrt140 vcruntime140 vcruntime140_1) DO IF NOT EXIST "%SystemRoot%\System32\%%F.dll" SET "runtimeOk="
IF DEFINED runtimeOk (
	CALL :Found "Visual C++ runtime (x64)" "14.!runtimeMinor!"
) ELSE CALL :Missing "Visual C++ runtime (x64), as new as the compiler" "winget install --id Microsoft.VCRedist.2015+.x64"

REM --- Visual Studio Code
SET "code="
FOR %%C IN (code.cmd) DO SET "code=%%~$PATH:C"
IF NOT DEFINED code IF EXIST "%LOCALAPPDATA%\Programs\Microsoft VS Code\bin\code.cmd" SET "code=%LOCALAPPDATA%\Programs\Microsoft VS Code\bin\code.cmd"
IF NOT DEFINED code IF EXIST "%ProgramFiles%\Microsoft VS Code\bin\code.cmd" SET "code=%ProgramFiles%\Microsoft VS Code\bin\code.cmd"
IF NOT DEFINED code (
	CALL :Missing "Visual Studio Code" "winget install --id Microsoft.VisualStudioCode"
	GOTO :Files
)
CALL :Found "Visual Studio Code" "!code!"
SET "extension="
FOR /F "usebackq delims=" %%E IN (`CALL "!code!" --list-extensions 2^>NUL`) DO IF /I "%%E"=="ms-vscode.cpptools" SET "extension=%%E"
IF DEFINED extension (
	CALL :Found "VS Code extension C/C++" "!extension!"
) ELSE CALL :Missing "VS Code extension C/C++" "code --install-extension ms-vscode.cpptools"

:Files
REM --- The files in the source tree that aren't built from source here
FOR %%F IN (
	"Image\DBOOT.img"
	"Image\DBOOT.sml"
	"src\ThirdParty\libffi\lib\ffi.lib"
	"src\ThirdParty\Scintilla\Scintilla.dll"
	"src\ThirdParty\Scintilla\Lexilla.dll"
	"src\ThirdParty\WebView2\WebView2Loader.dll"
) DO IF NOT EXIST "%~dp0%%~F" CALL :Missing "%%~F" "It is part of the source tree: download the tree again."

ECHO.
IF NOT "!missing!"=="0" (
	>&2 ECHO ERROR: !missing! missing. Run Install.cmd to install what is missing, or see doc\Prerequisites.md.
	EXIT /B 1
)

ECHO All prerequisites were found.
EXIT /B 0

:Found
ECHO   [ ok ]    %~1: %~2
EXIT /B 0

:Missing
SET /A missing+=1
ECHO   [MISSING] %~1
ECHO             %~2
EXIT /B 0
