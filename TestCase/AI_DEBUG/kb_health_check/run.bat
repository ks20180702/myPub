@echo off
chcp 65001 >nul
cd /d "%~dp0"
title KB Health Check
echo ============================================================
echo    KB Health Check  (zhi shi ku ti jian gong ju)
echo ============================================================
echo.

where python >nul 2>nul
if %errorlevel%==0 (
    python run.py
    goto :done
)

where py >nul 2>nul
if %errorlevel%==0 (
    py run.py
    goto :done
)

echo [ERROR] python not found in PATH.
echo Please install Python and add it to PATH, or install via Microsoft Store.

:done
echo.
echo ============================================================
echo Finished. Press any key to close...
pause >nul
