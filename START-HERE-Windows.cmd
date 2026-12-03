@echo off
setlocal EnableExtensions
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install-Windows.ps1"
if errorlevel 1 (
    echo Installation did not complete.
    pause
    exit /b 1
)
echo Installation complete. Open Plugin Load Analyzer from the Start Menu.
pause
