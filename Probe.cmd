@ECHO OFF
REM Run a Smalltalk probe script headless on a throwaway copy of Dolphin.img and print what it wrote.
REM   Probe.cmd script.st [timeoutSeconds]
REM The script's chunks are evaluated one by one by Probe.st; write output to the global Probe (a stream).
REM Compile and runtime errors are reported in the output, and the image always quits.
REM The exit code is 0 if every chunk ran, 1 if any failed, 98 on timeout, 99 if the harness itself failed, and 3 if an
REM assertion failed in a Debug VM. What the VM writes to stderr, failed assertions included, is printed after the output.
SETLOCAL
CD /D "%~dp0"
IF "%~1"=="" (
	ECHO Usage: Probe.cmd script.st [timeoutSeconds]
	EXIT /b 2
)
IF NOT EXIST "%~f1" (
	ECHO Probe script not found: %~f1
	EXIT /b 2
)
REM Set the user names and passwords for the database tests, if there are any.
IF EXIST Image\TestSettings.cmd CALL Image\TestSettings.cmd
SET DOLPHIN_PROBE_SCRIPT=%~f1
SET DOLPHIN_PROBE_OUT=%TEMP%\DolphinProbe-%RANDOM%%RANDOM%.txt
SET DOLPHIN_PROBE_ERR=%DOLPHIN_PROBE_OUT%.err
SET DOLPHIN_PROBE_TIMEOUT=%~2
IF "%DOLPHIN_PROBE_TIMEOUT%"=="" SET DOLPHIN_PROBE_TIMEOUT=300
REM A Debug VM reports a failed assertion on stderr and exits, rather than showing a message box. Set this to 0 beforehand
REM to get the message box.
IF "%DOLPHIN_ASSERT_TO_STDERR%"=="" SET DOLPHIN_ASSERT_TO_STDERR=1
REM The copy goes next to the real image, in Image\. Package paths and install-relative files are
REM relative to the root folder, which the VM finds from its own location (bin\).
COPY /Y Image\Dolphin.img Image\DolphinProbe.img >NUL && COPY /Y Image\Dolphin.sml Image\DolphinProbe.sml >NUL && COPY /Y Image\Dolphin.chg Image\DolphinProbe.chg >NUL || EXIT /b 2
bin\Dolphin Image\DolphinProbe.img -u -q -f Probe.st 2>"%DOLPHIN_PROBE_ERR%"
SET errorCode=%ERRORLEVEL%
DEL /Q Image\DolphinProbe.img Image\DolphinProbe.sml Image\DolphinProbe.chg Image\DolphinProbe.errors 2>NUL
IF EXIST "%DOLPHIN_PROBE_OUT%" (
	TYPE "%DOLPHIN_PROBE_OUT%"
	DEL /Q "%DOLPHIN_PROBE_OUT%"
) ELSE (
	ECHO No probe output was written.
)
FOR %%F IN ("%DOLPHIN_PROBE_ERR%") DO IF %%~zF GTR 0 (
	ECHO Written to stderr:
	TYPE "%DOLPHIN_PROBE_ERR%"
)
DEL /Q "%DOLPHIN_PROBE_ERR%" 2>NUL
ECHO Probe exit code: %errorCode%
EXIT /b %errorCode%
