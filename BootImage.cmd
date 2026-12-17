@ECHO OFF
REM Boot a new Smalltalk image, Image\Dolphin.img, with the VM in bin\. Run Build.cmd first.
REM Image\BootImage.cmd, which this calls, does the work. The exit code is 0 if the boot succeeded.
SETLOCAL
CALL "%~dp0Image\BootImage.cmd"
EXIT /B %ERRORLEVEL%
