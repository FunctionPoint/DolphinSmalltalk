@ECHO OFF
REM Build the Dolphin VM: the Release configuration, for x64. Only what has changed is compiled again.
REM It takes no arguments. Run Clean.cmd first to build everything again. The exit code is 0 if the build succeeded.
REM .vscode\Build.cmd, which this calls, finds and runs MSBuild; call that with arguments for other builds.
SETLOCAL
IF NOT "%~1"=="" (
	>&2 ECHO ERROR: Build.cmd takes no arguments. Run Clean.cmd first to build everything again.
	EXIT /B 1
)
CD /D "%~dp0"
CALL .vscode\Build.cmd Dolphin.slnx /m /p:Configuration=Release /p:Platform=x64
EXIT /B %ERRORLEVEL%
