@echo off
setlocal enabledelayedexpansion

echo ========================================
echo Rebuilding simple_odbc.dll with VARCHAR(30)
echo ========================================
echo.

cd /d "%~dp0"

REM Find Visual Studio Developer Command Prompt
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" set "VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"

if exist "%VSWHERE%" (
    for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
        set "VSINSTALLDIR=%%i"
    )
)

if not defined VSINSTALLDIR (
    echo ERROR: Could not find Visual Studio installation
    pause
    exit /b 1
)

echo Found Visual Studio at: %VSINSTALLDIR%
echo.

REM Setup x86 build environment
call "%VSINSTALLDIR%\VC\Auxiliary\Build\vcvars32.bat" >nul 2>&1

if errorlevel 1 (
    echo ERROR: Failed to setup build environment
    pause
    exit /b 1
)

echo Compiling simple_odbc.c...
cl.exe /nologo /W3 /O2 /LD /MD /Fe:simple_odbc.dll simple_odbc.c /link /DEF:simple_odbc.def odbc32.lib

if errorlevel 1 (
    echo.
    echo ERROR: Compilation failed
    pause
    exit /b 1
)

echo.
echo Build successful!
echo.
echo Deploying to Y:\RocsMiddleware\CreditStatus\ODBC\
copy /Y simple_odbc.dll Y:\RocsMiddleware\CreditStatus\ODBC\

if errorlevel 1 (
    echo ERROR: Failed to copy DLL
    pause
    exit /b 1
)

echo.
echo ========================================
echo SUCCESS! VARCHAR(30) driver deployed
echo ========================================
echo.
pause
