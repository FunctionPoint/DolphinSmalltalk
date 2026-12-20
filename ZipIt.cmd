@ECHO OFF
REM Zip the current folder tree into ..\<folder name>.zip, leaving out the files that
REM Visual Studio and the VM build generate. The Smalltalk images (Image\DBOOT.img/.sml and
REM Image\Dolphin.img/.sml/.chg) are included.
REM Usage: zipit [output.zip]      (default: ..\<current folder name>.zip)
REM Needs zip.exe (Info-ZIP) on the PATH.
SETLOCAL

WHERE zip >NUL 2>NUL
IF ERRORLEVEL 1 (
  ECHO zip.exe ^(Info-ZIP^) was not found on the PATH.
  EXIT /B 1
)

FOR %%I IN ("%CD%") DO SET "folder=%%~nxI"
IF "%~1"=="" (
  SET "zipfile=..\%folder%.zip"
) ELSE (
  SET "zipfile=%~1"
)
ECHO Zipping "%CD%" to: %zipfile%
IF EXIST "%zipfile%" DEL "%zipfile%"

REM -r recurse, -S include hidden and system files, -D no folder entries,
REM -X no extra file attributes, -q quiet.
REM .vs/*: Visual Studio's IntelliSense cache and solution user options.
REM src/obj/*: intermediate build files (objects, logs, generated Version.h).
REM bin/*: the built VM (Dolphin.exe, DLLs, PDBs); rebuild Dolphin.slnx to recreate it.
REM deploy/*: the copy that Deploy.cmd makes.
REM *.vcxproj.user: per-user Visual Studio project settings.
REM src/COM/...: files MIDL regenerates on every build from ActiveXHost.idl (which is kept).
zip -q -r -S -D -X "%zipfile%" . -x ^
    ".git/*" ^
    ".vs/*" ^
    "src/obj/*" ^
    "bin/*" ^
    "deploy/*" ^
    "*.vcxproj.user" ^
    "src/COM/ActiveXHost_h.h" "src/COM/ActiveXHost_i.c" "src/COM/ActiveXHost_p.c" "src/COM/ActiveXHost.tlb" "src/COM/axdlldata.c"
IF ERRORLEVEL 1 (
  ECHO Zip failed, code %ERRORLEVEL%.
  EXIT /B %ERRORLEVEL%
)
ECHO Done.
timeout 2
