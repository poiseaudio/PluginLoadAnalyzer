@echo off
setlocal EnableExtensions
cd /d "%~dp0"
echo.
echo Poise Audio - Plugin Load Analyzer 1.2.4 - Windows x64
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if defined VSCMD_VER if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" goto tools_ready
if not exist "%VSWHERE%" goto missing_vs
for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "POISE_VS=%%I"
if not defined POISE_VS goto missing_vs
call "%POISE_VS%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
if errorlevel 1 goto failed
:tools_ready
where cmake.exe >nul 2>&1
if errorlevel 1 if defined VSINSTALLDIR set "PATH=%VSINSTALLDIR%Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%PATH%"
where cmake.exe >nul 2>&1
if errorlevel 1 goto missing_cmake
set "POISE_GENERATOR=NMake Makefiles"
where ninja.exe >nul 2>&1
if not errorlevel 1 set "POISE_GENERATOR=Ninja"
if not defined POISE_JOBS set "POISE_JOBS=4"
cmake -S . -B build-windows -G "%POISE_GENERATOR%" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
if errorlevel 1 goto failed
cmake --build build-windows --config Release --parallel %POISE_JOBS%
if errorlevel 1 goto failed
ctest --test-dir build-windows -C Release --output-on-failure
if errorlevel 1 goto failed
set "POISE_OUTPUT=dist\Poise-Plugin-Load-Analyzer-1.2.4-Windows-x64"
if not exist "%POISE_OUTPUT%" mkdir "%POISE_OUTPUT%"
copy /y "build-windows\PluginLoadAnalyzer_artefacts\Release\Poise Plugin Load Analyzer.exe" "%POISE_OUTPUT%\" >nul
if errorlevel 1 goto failed
copy /y "build-windows\PluginLoadAnalyzer_artefacts\Release\PoiseScanWorker.exe" "%POISE_OUTPUT%\" >nul
if errorlevel 1 goto failed
copy /y LICENSE "%POISE_OUTPUT%\" >nul
copy /y THIRD-PARTY-NOTICES.md "%POISE_OUTPUT%\" >nul
echo.
echo Success. Your Windows application is in %POISE_OUTPUT%
if not "%POISE_NO_LAUNCH%"=="1" start "" "%POISE_OUTPUT%\Poise Plugin Load Analyzer.exe"
exit /b 0
:missing_vs
echo Install Visual Studio Build Tools with Desktop development with C++ and the Windows SDK.
goto failed
:missing_cmake
echo Install CMake or the Visual Studio C++ CMake tools, then run this file again.
goto failed
:failed
echo.
echo Build failed. The error is shown above.
if not "%POISE_NO_PAUSE%"=="1" pause
exit /b 1
