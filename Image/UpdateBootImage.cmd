@ECHO OFF
REM Rebuild the boot image itself. Like BootImage.cmd it starts in Image\, where Boot.st is.
CD /D "%~dp0"
..\bin\Dolphin "%~dp0DBOOT.img" UpdateBoot
IF %ERRORLEVEL% NEQ 0 (
  ECHO Boot failed, Code=%ERRORLEVEL%
  PAUSE
) else (
  DEL DBOOT.chg
)
