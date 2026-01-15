@echo off
REM Build simple ODBC driver with hardcoded data

echo ========================================
echo Building Simple ODBC Driver
echo ========================================
echo.

cd /d "%~dp0"

if exist "build" (
    rmdir /s /q build
)
mkdir build
cd build

echo Configuring CMake for 32-bit...
cmake .. -G "Visual Studio 17 2022" -A Win32

if errorlevel 1 (
    echo ERROR: CMake configuration failed
    pause
    exit /b 1
)

echo.
echo Building Release version...
cmake --build . --config Release

if errorlevel 1 (
    echo ERROR: Build failed
    pause
    exit /b 1
)

echo.
echo ========================================
echo Build Successful!
echo ========================================
echo.
echo DLL location: %~dp0build\Release\simple_odbc.dll
echo.
echo Next steps:
echo 1. Copy simple_odbc.dll to deployment folder
echo 2. Register ODBC DSN
echo 3. Test with your application
echo.
pause
