@echo off
setlocal enabledelayedexpansion
title Movie Duels weight mode 4
cd /d "%~dp0"
set "HERE=%~dp0"
if not defined GD set "GD=D:\Steam\steamapps\common\Jedi Academy\GameData"
set "ZIP=%HERE%..\src_build18.zip"
set "LOG=%HERE%build_log.txt"
echo Started %DATE% %TIME% > "%LOG%"
echo.
echo  Weight mode 4 for Movie Duels Build 18: every character, high jumps, rolls, Film Duels.
echo  It builds the game part again (5 to 15 minutes). The game is only touched at the very end, after a backup.
echo.
echo  1/3  checking...
set "PY="
python -c "import sys;sys.exit(sys.version_info<(3,8))" >nul 2>nul && set "PY=python"
if not defined PY py -3 -c "import sys;sys.exit(sys.version_info<(3,8))" >nul 2>nul && set "PY=py -3"
set "WHAT=Python 3 was not found"
if not defined PY goto bad
set "CM=cmake.exe"
where cmake.exe >nul 2>nul || set "CM=C:\Program Files\CMake\bin\cmake.exe"
set "WHAT=see the lines above. Nothing was changed in the game"
%PY% "%HERE%weight4.py" check || goto bad
echo.
echo  2/3  building...
set "WHAT=an old build folder could not be removed. Is a program using it?"
if exist "%HERE%build" rmdir /s /q "%HERE%build"
if exist "%HERE%src" rmdir /s /q "%HERE%src"
if exist "%HERE%build" goto bad
if exist "%HERE%src" goto bad
mkdir src
set "WHAT=the source could not be unpacked. Nothing was changed in the game"
"%SystemRoot%\System32\tar.exe" -xf "%ZIP%" -C src >> "%LOG%" 2>&1 || goto bad
if not exist src\CMakeLists.txt goto bad
%PY% "%HERE%weight4.py" source || goto bad
set "WHAT=the build failed. Nothing was changed in the game. Tell Claude: the weight 4 build stopped"
"%CM%" -G "Visual Studio 17 2022" -A x64 -DBuildSPKatarn=OFF -S src -B build >> "%LOG%" 2>&1 || goto bad
"%CM%" --build build --config Release --parallel --target MovieDuels-gamex86_64 >> "%LOG%" 2>&1 || goto bad
set "NEW="
for /r build %%f in (MovieDuels-gamex86_64.dll) do if exist "%%f" set "NEW=%%f"
if not defined NEW goto bad
if not exist out mkdir out
copy /y "%NEW%" out\StudioCore.dll >> "%LOG%" 2>&1 || goto bad
echo.
echo  3/3  backup, clips and the game file...
set "WHAT=see the lines above. Start this again, or Undo weight mode 4.bat to go back"
%PY% "%HERE%weight4.py" install || goto bad
echo OK %DATE% %TIME% >> "%LOG%"
rmdir /s /q "%HERE%build" >nul 2>nul
echo.
echo  Done. Start Movie Duels as always: weight mode 4 is on, also in Film Duels.bat.
echo  "Undo weight mode 4.bat" puts everything back.
echo.
if not defined QUIET pause
exit /b 0
:bad
cd /d "%HERE%"
echo.
echo  STOPPED: !WHAT!
echo STOPPED: !WHAT! >> "%LOG%"
echo.
if not defined QUIET pause
exit /b 1
