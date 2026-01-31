@echo off
REM ──────────────────────────────────────────────────────────────
REM  TaskFlow – Windows build script
REM  Prerequisites: CMake 3.20+, Visual Studio / MSVC (or MinGW)
REM ──────────────────────────────────────────────────────────────

echo ============================================
echo   Building TaskFlow for Windows
echo ============================================

if not exist build mkdir build
cd build

REM Configure (downloads dependencies on first run)
cmake .. -DCMAKE_BUILD_TYPE=Release
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configuration failed.
    pause
    exit /b 1
)

REM Build
cmake --build . --config Release --parallel
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed.
    pause
    exit /b 1
)

echo.
echo ============================================
echo   Build successful!
echo   Executable: build\Release\TaskFlow.exe
echo ============================================
echo.

REM Optional: create installer
echo To create an installer, run:
echo   cd build ^&^& cpack -C Release
echo.
pause
