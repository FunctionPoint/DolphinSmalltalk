@ECHO OFF
REM Run all the regression tests on Image\Dolphin.img. Run Build.cmd and BootImage.cmd first.
REM Image\TestImage.cmd, which this calls, does the work. The exit code is the number of failures plus errors.
SETLOCAL
CALL "%~dp0Image\TestImage.cmd"
EXIT /B %ERRORLEVEL%
