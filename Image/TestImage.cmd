@ECHO OFF
REM Run the regression tests on Dolphin.img. The tests' package paths are relative to the root folder, so run from there.
SETLOCAL
CD /D "%~dp0.."
REM Set the user names and passwords for the database tests, if there are any.
IF EXIST Image\TestSettings.cmd CALL Image\TestSettings.cmd
echo. >Image\Dolphin.errors
bin\Dolphin Image\Dolphin.img -u -f Image\RegressionTestsRun.st -q
set errorCode=%ERRORLEVEL%
TYPE Image\Dolphin.errors
EXIT /b %errorCode%
