@ECHO OFF
REM Start the Dolphin IDE on Image\Dolphin.img. Any arguments are passed on to the VM, after the image.
REM Runs from the root folder, so that relative package paths (Package manager install:) resolve against it.
SETLOCAL
CD /D "%~dp0"
REM Set the user names and passwords for the database tests, if there are any.
IF EXIST Image\TestSettings.cmd CALL Image\TestSettings.cmd
START "" "%~dp0bin\Dolphin.exe" "%~dp0Image\Dolphin.img" %*
