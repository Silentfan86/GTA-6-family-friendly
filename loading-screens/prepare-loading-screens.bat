@echo off
rem GTA 6 family-friendly: takes the loading screens with weapons and nightclubs out of the selection.
rem It builds two small mod files from YOUR OWN game files with vicerpf, which comes with ViceHook.
rem Your game files are only read, never changed.
setlocal enableextensions disabledelayedexpansion
title GTA 6 family-friendly - loading screens
cd /d "%~dp0"
echo.
echo  GTA 6 family-friendly: family-friendly loading screens
echo  Your game files are only read, never changed.
echo.

if not exist "%~dp0files\data.rpf\data\ui\loose\animatedloadingscreensdata.zmt.xml" goto nofiles

rem --- the mods folder: this folder is expected to sit inside it
for %%I in ("%~dp0..") do set "MODS=%%~fI"
if not exist "%MODS%\gta-6-family-friendly.asi" goto nomods

rem --- the game folder: usually two levels above mods (GTA 6\vodka\mods, GTA 6\tequila\mods)
set "GAME="
for %%I in ("%MODS%\.." "%MODS%\..\.." "%MODS%\..\..\..") do if not defined GAME if exist "%%~fI\data.rpf" set "GAME=%%~fI"
if defined GAME goto gamefound
echo  Drag your game folder (the one with data.rpf) into this window and press Enter:
set /p "GAME="
if not defined GAME goto nogame
set "GAME=%GAME:"=%"
if not exist "%GAME%\data.rpf" goto nogame
:gamefound

rem --- vicerpf.exe from the ViceHook download, folder "vicerpf"
set "TOOL="
for %%I in ("%~dp0vicerpf.exe" "%~dp0vicerpf\vicerpf.exe" "%MODS%\vicerpf.exe" "%MODS%\vicerpf\vicerpf.exe" "%MODS%\..\vicerpf\vicerpf.exe") do if not defined TOOL if exist "%%~fI" set "TOOL=%%~fI"
if defined TOOL goto toolfound
echo  Drag vicerpf.exe into this window and press Enter.
echo  You find it in the ViceHook download, in the folder "vicerpf":
set /p "TOOL="
if not defined TOOL goto notool
set "TOOL=%TOOL:"=%"
if not exist "%TOOL%" goto notool
:toolfound
for %%I in ("%TOOL%") do set "TOOLDIR=%%~dpI"

echo  Game:    %GAME%
echo  Mods:    %MODS%
echo  vicerpf: %TOOL%
echo.

set "LOADER=%MODS%\vicerpf_mods.dll"
if exist "%LOADER%" goto loaderok
if not exist "%TOOLDIR%vicerpf_mods.dll" goto noloader
:loaderok

rem --- build next to this file, so the finished files only have to be moved
set "WORK=%~dp0work"
if exist "%WORK%" rmdir /s /q "%WORK%"
echo  Building, this can take a minute and needs about 500 MB of free space for a moment ...
"%TOOL%" mod pack --loose -o "%WORK%" "%GAME%" "%~dp0files"
if errorlevel 1 goto packfailed
if not exist "%WORK%\stream\loading_screen_00.ztd" goto packfailed
if not exist "%WORK%\platform\data\ui\loose\animatedloadingscreensdata.zmt" goto packfailed

set "OUT=%MODS%\loose\gta-6-family-friendly"
if not exist "%OUT%\stream" mkdir "%OUT%\stream"
if not exist "%OUT%\platform\data\ui\loose" mkdir "%OUT%\platform\data\ui\loose"
copy /y "%WORK%\stream\loading_screen_00.ztd" "%OUT%\stream\loading_screen_00.ztd" >nul
if errorlevel 1 goto copyfailed
copy /y "%WORK%\platform\data\ui\loose\animatedloadingscreensdata.zmt" "%OUT%\platform\data\ui\loose\animatedloadingscreensdata.zmt" >nul
if errorlevel 1 goto copyfailed
if exist "%LOADER%" goto copied
copy /y "%TOOLDIR%vicerpf_mods.dll" "%LOADER%" >nul
if errorlevel 1 goto copyfailed
:copied
rmdir /s /q "%WORK%"

echo.
echo  Done. The loading screens change the next time you start the game.
echo  To undo this, delete the folder: %OUT%
set "RC=0"
goto end

:nofiles
echo  The folder "files" is missing. Please unzip the whole download first.
goto failed
:nomods
echo  gta-6-family-friendly.asi was not found next to this folder.
echo  Please copy the folder "loading-screens" into your mods folder, together with the .asi file.
goto failed
:nogame
echo  There is no data.rpf in that folder.
goto failed
:notool
echo  vicerpf.exe was not found.
goto failed
:noloader
echo  vicerpf_mods.dll is missing. It is in the same folder as vicerpf.exe in the ViceHook download.
goto failed
:packfailed
echo.
echo  vicerpf could not build the files, see above. The mod needs game build 1.0.2.1.
if exist "%WORK%" rmdir /s /q "%WORK%"
goto failed
:copyfailed
echo  The files could not be copied. Please close the game and try again.
if exist "%WORK%" rmdir /s /q "%WORK%"
:failed
echo.
echo  Nothing was done. Your game files are unchanged.
set "RC=1"
:end
echo.
if not defined FF_NOPAUSE pause
exit /b %RC%
