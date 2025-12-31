@echo off
setlocal enabledelayedexpansion

set ROOT=%~dp0
set BUILD_WIN=%ROOT%build\windows
set BUILD_NUM_FILE=%ROOT%build_number.txt

if not exist "%BUILD_WIN%" (
  mkdir "%BUILD_WIN%"
)

if not exist "%BUILD_NUM_FILE%" (
  echo 0 > "%BUILD_NUM_FILE%"
)

if "%WIN_TOOLCHAIN%"=="" (
  echo WIN_TOOLCHAIN not set. Please set WIN_TOOLCHAIN to your vcpkg toolchain file, e.g. ^<vcpkg^>\scripts\buildsystems\vcpkg.cmake
  exit /b 1
)

where cmake >nul 2>&1
if errorlevel 1 (
  echo CMake not found in PATH. Run from a Developer Command Prompt or add CMake to PATH.
  exit /b 1
)

echo -- Building Windows target with toolchain %WIN_TOOLCHAIN%
cmake -S "%ROOT%" -B "%BUILD_WIN%" -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="%WIN_TOOLCHAIN%" -A x64 || exit /b 1
cmake --build "%BUILD_WIN%" --config Release -- /m || exit /b 1

set /p OLDNUM=<"%BUILD_NUM_FILE%"
set /a NEWNUM=OLDNUM+1
echo %NEWNUM% > "%BUILD_NUM_FILE%"
echo Build number incremented: %OLDNUM% ^> %NEWNUM%
echo Artifacts at %BUILD_WIN%

endlocal
