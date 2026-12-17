@ECHO OFF
REM Boot Dolphin.img from DBOOT.img. The script and Boot.st are in Image\, next to the images, and the boot
REM starts here because the boot image files in Boot.st from the current folder; Boot.st then switches to
REM the root folder, which all its other paths are relative to.
CD /D "%~dp0"
del DBOOT.errors 2>nul
..\bin\Dolphin "%~dp0DBOOT.img"
IF %ERRORLEVEL% NEQ 0 (
  ECHO Boot failed, Code=%ERRORLEVEL%
  PAUSE
  exit /b %ERRORLEVEL%
)
