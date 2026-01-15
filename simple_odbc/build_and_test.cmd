@echo off
REM Build and test 32-bit ODBC driver

call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsamd64_x86.bat"

cd /d "c:\Users\matthew.heath\Git\DuckDBPreload\simple_odbc"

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
echo Check C:\tmp\SQL.LOG for ODBC trace
pause
