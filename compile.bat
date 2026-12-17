@echo off
setlocal
set "BUILD_DIR=build"

echo Configuring with CMake...
cmake -S . -B "%BUILD_DIR%"
if errorlevel 1 (
    echo Configure failed.
    exit /b 1
)

echo Building...
cmake --build "%BUILD_DIR%" --config Release
if errorlevel 1 (
    echo Build failed.
    exit /b 1
)

echo Build successful! Executable is in "%BUILD_DIR%"\Release\mafia_system.exe (or "%BUILD_DIR%"\mafia_system.exe with MinGW/Ninja).
endlocal
