@ECHO OFF
REM An example of booting an application's image: the Notepad sample, from the runtime (Smalltalk\Dolphin) and its own
REM folder, without the IDE or the tests. doc\Deploy.md describes how. Run Build.cmd first.
REM The boot saves Image\Notepad.img, with Notepad.sml and Notepad.chg. Errors go to Notepad.errors, next to the image.
REM Run the application with: bin\Dolphin.exe Image\Notepad.img [file]
CD /D "%~dp0.."
del Image\Notepad.errors 2>nul
bin\Dolphin -bootstrap "%~dp0Notepad.img" "Smalltalk\Samples\MVP\Notepad" -notests
IF %ERRORLEVEL% NEQ 0 (
  ECHO Boot failed, Code=%ERRORLEVEL%
  PAUSE
  exit /b %ERRORLEVEL%
)
ECHO Saved Image\Notepad.img. Run it with: bin\Dolphin.exe Image\Notepad.img
