@ECHO OFF
REM Copy the built VM, the product image and what the image opens while it runs
REM into the folder deploy\, where Dolphin starts by double-clicking Dolphin.exe.
REM Build the VM (Build.cmd) and boot the image (BootImage.cmd) first.
REM deploy\ is the installation folder: Dolphin.exe opens the Dolphin.img next
REM to it, and Resources\ and Smalltalk\ are found relative to it.
SETLOCAL
CD /D "%~dp0"
SET "target=%~dp0deploy"

ECHO Deploying binaries and image to: .\deploy

FOR %%F IN (bin\Dolphin.exe bin\DolphinDR.dll bin\Scintilla.dll bin\Lexilla.dll bin\WebView2Loader.dll Image\Dolphin.img Image\Dolphin.sml Image\Dolphin.chg) DO (
  IF NOT EXIST "%%F" (
    ECHO %%F was not found: build the VM and boot the image first.
    EXIT /B 1
  )
)

IF NOT EXIST "%target%" MKDIR "%target%"
FOR %%F IN (bin\Dolphin.exe bin\DolphinDR.dll bin\Scintilla.dll bin\Lexilla.dll bin\WebView2Loader.dll Image\Dolphin.img Image\Dolphin.sml Image\Dolphin.chg) DO (
  COPY /Y "%%F" "%target%\" >NUL
  IF ERRORLEVEL 1 (
    ECHO Copying %%F failed.
    EXIT /B 1
  )
)

REM Robocopy's exit codes below 8 mean success.
FOR %%D IN (Resources Smalltalk) DO (
  ROBOCOPY "%%D" "%target%\%%D" /MIR /NFL /NDL /NJH /NJS /NP >NUL
  IF ERRORLEVEL 8 (
    ECHO Copying %%D failed.
    EXIT /B 1
  )
)

ECHO Done

timeout 3
