Write-Host "Finding Visual Studio..." -ForegroundColor Yellow

# Try to find vswhere
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) {
    $vswhere = "$env:ProgramFiles\Microsoft Visual Studio\Installer\vswhere.exe"
}

if (Test-Path $vswhere) {
    $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if ($vsPath) {
        Write-Host "Found VS at: $vsPath" -ForegroundColor Green

        $vcvars = Join-Path $vsPath "VC\Auxiliary\Build\vcvars32.bat"

        # Create a temporary batch file to run vcvars and then compile
        $tempBat = Join-Path $PSScriptRoot "temp_compile.bat"

        $batContent = @"
@echo off
call "$vcvars"
cd /d "$PSScriptRoot"
cl.exe /nologo /W3 /O2 /LD /MD /Fe:simple_odbc.dll simple_odbc.c /link /DEF:simple_odbc.def odbc32.lib
exit /b %ERRORLEVEL%
"@

        Set-Content -Path $tempBat -Value $batContent -Encoding ASCII

        Write-Host "Compiling..." -ForegroundColor Yellow
        & cmd.exe /c $tempBat 2>&1 | Tee-Object -Variable output
        $exitCode = $LASTEXITCODE
        Write-Host "Output: $output"

        Remove-Item $tempBat -ErrorAction SilentlyContinue

        if ($exitCode -eq 0) {
            Write-Host "SUCCESS! DLL compiled" -ForegroundColor Green
            Write-Host "Copying to Y:\RocsMiddleware\CreditStatus\ODBC\" -ForegroundColor Yellow
            Copy-Item -Path "simple_odbc.dll" -Destination "Y:\RocsMiddleware\CreditStatus\ODBC\" -Force
            Write-Host "DONE! VARCHAR(30) driver is deployed" -ForegroundColor Green
        } else {
            Write-Host "Compilation failed with exit code $exitCode" -ForegroundColor Red
        }
    } else {
        Write-Host "VS not found with vswhere" -ForegroundColor Red
    }
} else {
    Write-Host "vswhere.exe not found" -ForegroundColor Red
}
