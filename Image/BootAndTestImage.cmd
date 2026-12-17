@ECHO OFF
CALL "%~dp0BootImage.cmd"
IF %ERRORLEVEL% NEQ 0 (
  echo Aborting.
  exit /b %ERRORLEVEL%
)
CALL "%~dp0TestImage.cmd"
