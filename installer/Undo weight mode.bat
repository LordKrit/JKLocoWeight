@echo off
title Undo the weight mode
cd /d "%~dp0"
if not defined GD set "GD=D:\Steam\steamapps\common\Jedi Academy\GameData"
set "PY="
python -c "import sys;sys.exit(sys.version_info<(3,8))" >nul 2>nul && set "PY=python"
if not defined PY set "PY=py -3"
echo.
%PY% weight.py undo
echo.
if not defined QUIET pause
