# Install Visual Studio Build Tools and Build 32-bit DuckDB ODBC

## Step 1: Install Visual Studio Build Tools

1. **Download Build Tools for Visual Studio 2022**
   - Go to: https://visualstudio.microsoft.com/downloads/
   - Scroll down to "Tools for Visual Studio"
   - Click "Build Tools for Visual Studio 2022"
   - Download size: ~7GB

2. **Run the installer**
   - Run `vs_BuildTools.exe`
   - When the Visual Studio Installer opens, select:
     - ✅ **Desktop development with C++**
   - On the right side, make sure these are checked:
     - ✅ MSVC v143 - VS 2022 C++ x64/x86 build tools
     - ✅ Windows 11 SDK (or Windows 10 SDK)
     - ✅ CMake tools for Windows
   - Click "Install"
   - Installation takes 15-30 minutes

## Step 2: Build the 32-bit ODBC Driver

1. **Open x86 Native Tools Command Prompt**
   - Press `Win` key
   - Type: `x86 Native Tools Command Prompt for VS 2022`
   - Click to open

2. **Navigate to project directory**
   ```cmd
   cd C:\Users\matthew.heath\Git\DuckDBPreload
   ```

3. **Run the build script**
   ```cmd
   build_32bit_odbc.cmd
   ```

4. **Wait for build to complete** (10-30 minutes)

## Step 3: Install the Driver

1. **Create directory** (in admin command prompt or PowerShell):
   ```cmd
   mkdir "C:\Program Files (x86)\DuckDB"
   ```

2. **Copy the DLL**:
   ```cmd
   copy duckdb-odbc\build32\Release\duckdb_odbc.dll "C:\Program Files (x86)\DuckDB\"
   ```

## Step 4: Configure ODBC DSN

1. **Double-click** `setup_duckdb_dsn.reg`
2. Click "Yes" to confirm
3. Approve UAC prompt

## Step 5: Verify

1. Open 32-bit ODBC Administrator:
   - Press `Win + R`
   - Type: `C:\Windows\SysWOW64\odbcad32.exe`
   - Press Enter

2. Go to "System DSN" tab
3. You should see "DuckDB" listed

Done!
