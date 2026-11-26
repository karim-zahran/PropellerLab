@echo off
setlocal
pushd "%~dp0"
if not exist "build" mkdir "build"
where cl.exe >nul 2>&1 && goto msvc
where g++.exe >nul 2>&1 && goto gcc
set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%vswhere%" goto missing
for /f "usebackq delims=" %%i in (`"%vswhere%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "vsroot=%%i"
if not defined vsroot goto missing
call "%vsroot%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul
if errorlevel 1 goto failed
:msvc
echo Building hover.exe with Microsoft C++ ...
cl /nologo /std:c++17 /EHsc /O2 src\hover.cpp /Febuild\hover.exe /Fobuild\hover.obj
if errorlevel 1 goto failed
goto run
:gcc
echo Building hover.exe with GNU C++ ...
g++ -std=c++17 -O2 src\hover.cpp -o build\hover.exe
if errorlevel 1 goto failed
:run
echo.
build\hover.exe %*
if errorlevel 1 goto failed
echo.
echo Open output\comparison.csv to explore the results.
pause
popd
exit /b 0
:missing
echo A C++17 compiler is required. Install Visual Studio Build Tools with
echo the "Desktop development with C++" workload, or use the online steps in README.md.
:failed
pause
popd
exit /b 1
