@ECHO OFF
REM Install what is missing to build the Dolphin VM and boot a new image.
REM   Install.cmd
REM Run it from an ordinary Command Prompt, not as administrator: Windows asks for rights when an installer needs them.
REM It runs Prerequisites.cmd to find what is missing, shows what it will install and asks once. It removes nothing, and
REM doesn't change Build Tools that are already there: it only says which components to add. Visual Studio is ignored.
REM The exit code is 0 if everything is there at the end, 3010 if Windows must be restarted first, and otherwise 1.
REM See doc\Prerequisites.md. This script looks for the names that Prerequisites.cmd prints after [MISSING].
SETLOCAL EnableExtensions EnableDelayedExpansion

SET "report=%TEMP%\DolphinPrerequisites-%RANDOM%%RANDOM%.txt"
SET "wingetOptions=--exact --source winget"
SET "workload=Microsoft.VisualStudio.Workload.VCTools"
SET "vcTools=Microsoft.VisualStudio.Component.VC.Tools.x86.x64"
SET "vcAtl=Microsoft.VisualStudio.Component.VC.ATL"
SET "winSdk=Microsoft.VisualStudio.Component.Windows11SDK.26100"
SET "restart="

CALL :Check
IF "!checkCode!"=="0" (
	DEL "!report!" 2>NUL
	ECHO There is nothing to install.
	EXIT /B 0
)

REM --- Work out what to do about each missing item
SET "installCode="
SET "installExtension="
SET "installTools="
SET "installRuntime="
SET "components="
SET "blocked="
CALL :IfMissing "64-bit Windows" blocked
CALL :IfMissing "Windows 11" blocked
CALL :IfMissing "Image\" blocked
CALL :IfMissing "src\" blocked
CALL :IfMissing "Visual Studio Code" installCode
CALL :IfMissing "VS Code extension" installExtension
CALL :IfMissing "Build Tools for Visual Studio 2026" installTools
CALL :IfMissing "Visual C++ runtime" installRuntime
IF DEFINED installCode SET "installExtension=1"
IF DEFINED installTools (
	REM The Build Tools bring the runtime with them
	SET "installRuntime="
) ELSE (
	CALL :IfMissing "MSBuild" components
	CALL :IfMissing "MSVC x64 build tools" components
	CALL :IfMissing "C++ ATL" components
	CALL :IfMissing "Windows SDK" components
)
DEL "!report!" 2>NUL

IF DEFINED blocked (
	>&2 ECHO ERROR: this script can't install a newer Windows or files of the source tree. Nothing was installed.
	EXIT /B 1
)
IF DEFINED components (
	ECHO The Build Tools for Visual Studio 2026 are installed, but without everything that Dolphin needs.
	ECHO This script doesn't change them. Start Visual Studio Installer, choose Modify, and add what is marked MISSING
	ECHO above, under Individual components.
	ECHO.
)
SET "useWinget=!installCode!!installTools!!installRuntime!"
IF NOT DEFINED useWinget IF NOT DEFINED installExtension (
	>&2 ECHO ERROR: there is nothing that this script can install. Add the components and run Prerequisites.cmd.
	EXIT /B 1
)
IF DEFINED useWinget (
	winget --version >NUL 2>NUL
	IF !ERRORLEVEL! NEQ 0 (
		>&2 ECHO ERROR: winget doesn't work yet. On a new PC, open Microsoft Store, update the app "App Installer", sign out of
		>&2 ECHO Windows and in again, and run this script again. Nothing was installed.
		EXIT /B 1
	)
)

REM --- Show what will be installed, and ask
ECHO This script will install:
IF DEFINED installCode ECHO   - Visual Studio Code, for the current user
IF DEFINED installExtension ECHO   - The VS Code extension C/C++ ^(ms-vscode.cpptools^)
IF DEFINED installTools (
	ECHO   - Build Tools for Visual Studio 2026, with the C++ tools, ATL and the Windows 11 SDK.
	ECHO     This is a download of several GB, and Windows asks for administrator rights.
)
IF DEFINED installRuntime ECHO   - Visual C++ runtime ^(x64^), or an update of it. Windows asks for administrator rights.
ECHO.
ECHO All of it comes from Microsoft, under Microsoft's licence terms. The installers run without showing those terms, so
ECHO answer Y only if you accept them:
IF DEFINED installCode ECHO   https://code.visualstudio.com/license
IF DEFINED installExtension ECHO   https://marketplace.visualstudio.com/items/ms-vscode.cpptools/license
IF DEFINED installTools (ECHO   https://visualstudio.microsoft.com/license-terms/) ELSE IF DEFINED installRuntime ECHO   https://visualstudio.microsoft.com/license-terms/
ECHO.
CHOICE /C YN /N /M "Install this now? [Y/N] "
IF !ERRORLEVEL! NEQ 1 (
	ECHO Nothing was installed.
	EXIT /B 1
)

REM --- Install, the small items first, and stop at the first failure
IF DEFINED installCode (
	ECHO.
	ECHO Installing Visual Studio Code...
	winget install --id Microsoft.VisualStudioCode %wingetOptions% --scope user --no-upgrade
	CALL :Result "Visual Studio Code" !ERRORLEVEL! || EXIT /B 1
)
IF DEFINED installExtension (
	ECHO.
	ECHO Installing the VS Code extension C/C++...
	CALL :FindCode
	IF NOT DEFINED code (
		>&2 ECHO ERROR: code.cmd of Visual Studio Code was not found. Open a new Command Prompt and run this script again.
		EXIT /B 1
	)
	CALL "!code!" --install-extension ms-vscode.cpptools
	CALL :Result "The VS Code extension C/C++" !ERRORLEVEL! || EXIT /B 1
)
IF DEFINED installTools (
	ECHO.
	ECHO Installing the Build Tools. This can take a long time...
	winget install --id Microsoft.VisualStudio.BuildTools %wingetOptions% --override "--passive --wait --norestart --add %workload% --add %vcTools% --add %vcAtl% --add %winSdk%"
	CALL :Result "Build Tools for Visual Studio 2026" !ERRORLEVEL! || EXIT /B 1
)
IF DEFINED installRuntime (
	CALL :InstallRuntime || EXIT /B 1
)
IF DEFINED restart GOTO :Restart

REM --- Check the result. The runtime is installed here only if the Build Tools didn't bring it.
ECHO.
CALL :Check
IF "!checkCode!"=="0" GOTO :Done
IF DEFINED installTools (
	SET "installRuntime="
	CALL :IfMissing "Visual C++ runtime" installRuntime
	IF DEFINED installRuntime (
		CALL :InstallRuntime || EXIT /B 1
		IF DEFINED restart GOTO :Restart
		CALL :Check
	)
)
:Done
DEL "!report!" 2>NUL
IF NOT "!checkCode!"=="0" EXIT /B 1
ECHO Open a new Command Prompt to build: this one doesn't find programs that were just installed.
EXIT /B 0

:Restart
DEL "!report!" 2>NUL
ECHO.
ECHO Restart Windows to finish the installation, and then run Prerequisites.cmd.
EXIT /B 3010

REM Run Prerequisites.cmd and show its output. Sets checkCode to its exit code and leaves the output in the report file.
:Check
CALL "%~dp0Prerequisites.cmd" >"!report!" 2>&1
SET "checkCode=!ERRORLEVEL!"
TYPE "!report!"
ECHO.
EXIT /B 0

REM :IfMissing name variable - set the variable to 1 if the report has a missing item whose name starts with this
:IfMissing
SET "name=%~1"
FINDSTR /L /C:"[MISSING] !name:\=\\!" "!report!" >NUL && SET "%~2=1"
EXIT /B 0

:InstallRuntime
ECHO.
ECHO Installing the Visual C++ runtime...
winget install --id Microsoft.VCRedist.2015+.x64 %wingetOptions%
CALL :Result "Visual C++ runtime" !ERRORLEVEL!
EXIT /B !ERRORLEVEL!

REM :Result name exitCode - fails if the exit code means a failure. 3010 and -1978334967 (winget's 0x8A150109) mean that the
REM installation succeeded, but needs a restart.
:Result
IF "%~2"=="0" EXIT /B 0
IF "%~2"=="3010" SET "restart=1"
IF "%~2"=="-1978334967" SET "restart=1"
IF "%~2"=="3010" EXIT /B 0
IF "%~2"=="-1978334967" EXIT /B 0
>&2 ECHO ERROR: %~1 was not installed, code %~2. Installation stopped here; see the messages above.
>&2 ECHO If they ask for a restart, restart Windows first. You can run this script again: it continues with what is missing.
EXIT /B 1

REM A program that was just installed isn't on the PATH of this window yet, so look where VS Code installs itself too
:FindCode
SET "code="
FOR %%C IN (code.cmd) DO SET "code=%%~$PATH:C"
IF NOT DEFINED code IF EXIST "%LOCALAPPDATA%\Programs\Microsoft VS Code\bin\code.cmd" SET "code=%LOCALAPPDATA%\Programs\Microsoft VS Code\bin\code.cmd"
IF NOT DEFINED code IF EXIST "%ProgramFiles%\Microsoft VS Code\bin\code.cmd" SET "code=%ProgramFiles%\Microsoft VS Code\bin\code.cmd"
EXIT /B 0
