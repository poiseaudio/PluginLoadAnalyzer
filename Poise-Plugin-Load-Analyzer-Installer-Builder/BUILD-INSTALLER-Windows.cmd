@echo off
setlocal EnableExtensions
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Windows\Build-Installer.ps1" %*
set "POISE_RESULT=%ERRORLEVEL%"
echo.
if not "%POISE_RESULT%"=="0" echo Installer build failed. See the message above.
pause
exit /b %POISE_RESULT%
