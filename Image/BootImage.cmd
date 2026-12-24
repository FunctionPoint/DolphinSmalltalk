@ECHO OFF
REM Boot Dolphin.img from the sources alone, with the VM in bin\. The VM builds the kernel from the base package
REM and starts a session in it, which boots the product with Bootstrap.st and saves it as Image\Dolphin.img.
REM Errors go to Dolphin.errors, next to the image.
CD /D "%~dp0.."
del Image\Dolphin.errors 2>nul
bin\Dolphin -bootstrap "%~dp0Dolphin.img"
IF %ERRORLEVEL% NEQ 0 (
  ECHO Boot failed, Code=%ERRORLEVEL%
  PAUSE
  exit /b %ERRORLEVEL%
)
