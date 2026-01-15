$ErrorActionPreference = "Stop"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Direct compile of simple_odbc.dll" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Find Visual Studio installation
$vsPath = "C:\Program Files\Microsoft Visual Studio\2022\Community"
if (-not (Test-Path $vsPath)) {
    Write-Host "ERROR: Visual Studio 2022 Community not found at $vsPath" -ForegroundColor Red
    exit 1
}

# Setup environment for 32-bit build
$vcvarsall = Join-Path $vsPath "VC\Auxiliary\Build\vcvarsall.bat"
if (-not (Test-Path $vcvarsall)) {
    Write-Host "ERROR: vcvarsall.bat not found" -ForegroundColor Red
    exit 1
}

Write-Host "Setting up Visual Studio environment for x86..." -ForegroundColor Yellow

# Run vcvarsall and compile in one go
$buildScript = @"
@echo off
call "$vcvarsall" x86 > nul
cd /d "$PSScriptRoot"
echo Compiling simple_odbc.c...
cl.exe /nologo /W3 /O2 /LD /MD /Fe:simple_odbc.dll simple_odbc.c /link /DEF:simple_odbc.def odbc32.lib
if errorlevel 1 (
    echo Build FAILED
    exit /b 1
)
echo.
echo Build successful!
echo.
echo Deploying to Y:\RocsMiddleware\CreditStatus\ODBC\
copy /Y simple_odbc.dll Y:\RocsMiddleware\CreditStatus\ODBC\
"@

$tempBat = Join-Path $PSScriptRoot "temp_build.bat"
$buildScript | Out-File -FilePath $tempBat -Encoding ASCII

# Execute the batch file
& cmd.exe /c $tempBat

# Cleanup
Remove-Item $tempBat -ErrorAction SilentlyContinue

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Done!" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
