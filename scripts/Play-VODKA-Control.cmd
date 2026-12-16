@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if /i "%~1"=="--check" goto check
if not "%~1"=="" exit /b 2
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0launch-vodka.ps1" -Control
if errorlevel 1 pause
exit /b %errorlevel%
:check
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0launch-vodka.ps1" -Control -Check
exit /b %errorlevel%
