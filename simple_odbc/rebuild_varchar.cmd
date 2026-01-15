@echo off
REM Quick rebuild after VARCHAR change

cd /d "%~dp0build"

echo Building with CMake...
"C:\Program Files\CMake\bin\cmake.exe" --build . --config Release

if errorlevel 1 (
    echo ERROR: Build failed
    pause
    exit /b 1
)

echo.
echo Build successful!
echo Deploying to Y:\RocsMiddleware\CreditStatus\ODBC\
copy /Y Release\simple_odbc.dll Y:\RocsMiddleware\CreditStatus\ODBC\

echo.
echo Done! simple_odbc.dll has been updated with VARCHAR(30) support.
pause
