@echo off
REM Build and test DSN-less connection

call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsamd64_x86.bat"

cd /d "c:\Users\matthew.heath\Git\DuckDBPreload\simple_odbc"

del /q simple_odbc_debug.log 2>nul
del /q C:\tmp\simple_odbc_debug.log 2>nul

echo Compiling test program...
cl /W3 test_dsnless.c /Fe:test_dsnless.exe odbc32.lib

if errorlevel 1 (
    echo ERROR: Compilation failed
    exit /b 1
)

echo.
echo Running test...
echo.
test_dsnless.exe

echo.
echo === DEBUG LOG ===
type C:\tmp\simple_odbc_debug.log 2>nul
