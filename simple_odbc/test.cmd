@echo off
REM Compile and run the test program

echo Compiling test program...
cl /W3 test_fake_odbc.c /Fe:test_fake_odbc.exe odbc32.lib

if errorlevel 1 (
    echo ERROR: Compilation failed
    pause
    exit /b 1
)

echo.
echo Running test...
echo.
test_fake_odbc.exe

echo.
pause
