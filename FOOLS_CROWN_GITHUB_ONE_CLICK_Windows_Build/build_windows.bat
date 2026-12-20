@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul
if errorlevel 1 (
  echo CMake was not found. Install CMake 3.22+ and add it to PATH.
  pause
  exit /b 1
)
if not exist build mkdir build
cmake -S . -B build -A x64
if errorlevel 1 (
  echo CMake configure failed. Check Visual Studio 2022 C++ workload and internet connection.
  pause
  exit /b 1
)
cmake --build build --config Release --target FoolsCrown_VST3
if errorlevel 1 (
  echo Build failed. See compiler output above.
  pause
  exit /b 1
)
echo.
echo Build finished. Look in build\FoolsCrown_artefacts\Release\VST3\
pause
