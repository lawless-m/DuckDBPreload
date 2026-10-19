$ErrorActionPreference = "Stop"

Write-Host "Building simple_odbc.dll..."

# Find Visual Studio
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (!(Test-Path $vswhere)) {
    $vswhere = "${env:ProgramFiles}\Microsoft Visual Studio\Installer\vswhere.exe"
}

$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath

if (!$vsPath) {
    Write-Error "Could not find Visual Studio"
    exit 1
}

Write-Host "Found Visual Studio at: $vsPath"

# Setup build environment
Push-Location "$PSScriptRoot"
cmd /c "`"$vsPath\VC\Auxiliary\Build\vcvars32.bat`" && cl.exe /nologo /W3 /O2 /LD /MD /Fe:simple_odbc.dll simple_odbc.c /link /DEF:simple_odbc.def odbc32.lib"

if ($LASTEXITCODE -ne 0) {
    Write-Error "Build failed"
    exit 1
}

Write-Host "Build successful!"
Write-Host "Deploying to Y:\RocsMiddleware\CreditStatus\ODBC\"

Copy-Item simple_odbc.dll Y:\RocsMiddleware\CreditStatus\ODBC\ -Force

Write-Host "SUCCESS! Driver deployed"
Pop-Location
