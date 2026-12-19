@ECHO OFF
REM Delete everything that building the VM generates, for all configurations, so that Build.cmd builds it all again,
REM and the copy in deploy\ that Deploy.cmd makes. The images in Image\ and the sources are left alone. The exit code is 0 if everything was deleted.
SETLOCAL
CD /D "%~dp0"
REM Delete the copies of Dolphin.exe first: this fails while Dolphin runs, and then nothing else should go either
FOR %%F IN (bin\Dolphin.exe deploy\Dolphin.exe) DO IF EXIST "%%F" DEL /F /Q "%%F" >NUL 2>NUL
FOR %%F IN (bin\Dolphin.exe deploy\Dolphin.exe) DO IF EXIST "%%F" (
	>&2 ECHO ERROR: %%F is in use. Close Dolphin and run this script again.
	EXIT /B 1
)
IF EXIST bin RMDIR /S /Q bin
IF EXIST src\obj RMDIR /S /Q src\obj
IF EXIST deploy RMDIR /S /Q deploy
REM What MIDL generates from ActiveXHost.idl
FOR %%F IN (ActiveXHost_h.h ActiveXHost_i.c ActiveXHost_p.c ActiveXHost.tlb dlldata.c) DO IF EXIST "src\COM\%%F" DEL /F /Q "src\COM\%%F"
SET "left="
FOR %%F IN (bin src\obj deploy src\COM\ActiveXHost_h.h src\COM\ActiveXHost_i.c src\COM\ActiveXHost_p.c src\COM\ActiveXHost.tlb src\COM\dlldata.c) DO IF EXIST "%%F" (
	SET "left=1"
	>&2 ECHO ERROR: %%F could not be deleted completely. A program may be using it.
)
IF DEFINED left EXIT /B 1
ECHO The build output and deploy were deleted. Run Build.cmd to build the VM again.
EXIT /B 0
