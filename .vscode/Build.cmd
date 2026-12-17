@ECHO OFF
REM Run MSBuild from the Build Tools for Visual Studio 2026, wherever they are installed, with the arguments given.
REM Visual Studio itself is never used, so it can be installed and uninstalled freely.
REM The tasks in tasks.json call it. GenerateCompileCommands.ps1 looks for MSBuild in the same way.
SETLOCAL EnableExtensions EnableDelayedExpansion
SET "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
SET vs18=-products Microsoft.VisualStudio.Product.BuildTools -version "[18.0,19.0)" -latest
SET "vcTools=Microsoft.VisualStudio.Component.VC.Tools.x86.x64"
SET "vcAtl=Microsoft.VisualStudio.Component.VC.ATL"
SET "msbuild="
REM Prefer an installation that has ATL too, which the VM needs
IF EXIST "!vswhere!" (
	FOR /F "usebackq delims=" %%P IN (`CALL "!vswhere!" !vs18! -requires %vcTools% %vcAtl% -property installationPath`) DO SET "msbuild=%%P\MSBuild\Current\Bin\MSBuild.exe"
	IF NOT DEFINED msbuild FOR /F "usebackq delims=" %%P IN (`CALL "!vswhere!" !vs18! -requires %vcTools% -property installationPath`) DO SET "msbuild=%%P\MSBuild\Current\Bin\MSBuild.exe"
)
IF NOT DEFINED msbuild (
	>&2 ECHO ERROR: the Build Tools for Visual Studio 2026, with the C++ tools, were not found. Run Install.cmd.
	EXIT /B 1
)
SETLOCAL DisableDelayedExpansion
REM A developer prompt of Visual Studio sets these to its own compiler, and MSBuild would use them
SET "VCToolsVersion="
SET "VCToolsInstallDir="
"%msbuild%" %*
EXIT /B %ERRORLEVEL%
