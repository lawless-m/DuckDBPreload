# Building 32-bit DuckDB ODBC Driver

## Why 32-bit?

DuckDB only releases 64-bit ODBC drivers officially. However, many legacy applications (like Microsoft Report Builder, older versions of Excel, legacy business applications) are 32-bit and cannot use 64-bit ODBC drivers.

**Important**: 32-bit applications can ONLY connect to 32-bit ODBC drivers. 64-bit applications can ONLY connect to 64-bit ODBC drivers.

## Prerequisites

1. **Visual Studio 2019 or 2022** (Community, Professional, or Enterprise)
   - Download from: https://visualstudio.microsoft.com/downloads/
   - Required workload: "Desktop development with C++"
   - Make sure to include CMake tools

2. **Git** (already installed if you cloned this repo)

3. **Source Code** (already cloned in this project)
   - The `duckdb-odbc` folder contains the source

## Build Process

### Method 1: Using the Build Script (Recommended)

1. Open **Start Menu** → **Visual Studio 2022** → **x86 Native Tools Command Prompt for VS 2022**
   - **IMPORTANT**: Must be the **x86** (32-bit) prompt, NOT x64

2. Navigate to this project:
   ```cmd
   cd C:\Users\matthew.heath\Git\DuckDBPreload
   ```

3. Run the build script:
   ```cmd
   build_32bit_odbc.cmd
   ```

4. Wait for the build to complete (may take 10-30 minutes)

5. The 32-bit DLL will be at:
   ```
   duckdb-odbc\build32\Release\duckdb_odbc.dll
   ```

### Method 2: Manual Build

If you prefer to build manually:

1. Open **x86 Native Tools Command Prompt for VS 2022**

2. Navigate and configure:
   ```cmd
   cd C:\Users\matthew.heath\Git\DuckDBPreload\duckdb-odbc
   mkdir build32
   cd build32
   cmake .. -G "Visual Studio 17 2022" -A Win32
   ```

3. Build:
   ```cmd
   cmake --build . --config Release
   ```

4. The DLL will be at:
   ```
   build32\Release\duckdb_odbc.dll
   ```

## Installation

After building:

1. **Create the installation directory**:
   ```cmd
   mkdir "C:\Program Files (x86)\DuckDB"
   ```

2. **Copy the DLL** (requires admin):
   ```cmd
   copy duckdb-odbc\build32\Release\duckdb_odbc.dll "C:\Program Files (x86)\DuckDB\"
   ```

3. **Verify the file**:
   ```cmd
   dir "C:\Program Files (x86)\DuckDB\duckdb_odbc.dll"
   ```

4. **Import the registry file**:
   - Double-click `setup_duckdb_dsn.reg`
   - Approve the UAC prompt
   - Click "Yes" to confirm

## Verification

### Check the DSN

1. Open **32-bit ODBC Administrator**:
   - Press `Win + R`
   - Type: `C:\Windows\SysWOW64\odbcad32.exe`
   - Press Enter
   - **IMPORTANT**: Must use `SysWOW64` version for 32-bit drivers

2. Go to **System DSN** tab

3. You should see "DuckDB" listed

### Test Connection

From the 32-bit ODBC Administrator:

1. Select "DuckDB" DSN
2. Click "Configure"
3. Click "Test" (if available)

Or use your 32-bit application and try:
```sql
SELECT * FROM export.scheme.AccountsReceivable_Customer;
```

## Troubleshooting

### Build Errors

**Error: "CMake not found"**
- Solution: Make sure you opened the **Visual Studio x86 Native Tools Command Prompt**, not a regular command prompt

**Error: "Cannot open include file: 'windows.h'"**
- Solution: Install the "Windows SDK" via Visual Studio Installer

**Error: "MSBuild failed"**
- Solution: Check you have enough disk space (build needs ~5GB)
- Try cleaning: `rmdir /s /q build32` and rebuild

### Installation Errors

**Error: "Access denied" when copying DLL**
- Solution: Run the command prompt as Administrator

**Error: "Driver not found" in ODBC Administrator**
- Verify the path: `dir "C:\Program Files (x86)\DuckDB\duckdb_odbc.dll"`
- Check registry: `reg query "HKLM\SOFTWARE\ODBC\ODBC.INI\DuckDB" /v Driver`

### Application Connection Errors

**Error: "Data source name not found"**
- Make sure you're using the **32-bit ODBC Administrator**: `C:\Windows\SysWOW64\odbcad32.exe`
- The 64-bit version (`System32\odbcad32.exe`) shows different DSNs

**Error: "Architecture mismatch"**
- Your application is 64-bit but you installed a 32-bit driver
- Build the 64-bit version instead (change `-A Win32` to `-A x64`)

## 64-bit vs 32-bit

### Which do I need?

- **32-bit ODBC driver** for: 32-bit Excel, 32-bit Access, Microsoft Report Builder, legacy apps
- **64-bit ODBC driver** for: 64-bit Excel, 64-bit Access, Power BI Desktop, modern apps

### How to check your application's architecture?

**For Excel:**
- Open Excel
- File → Account → About Excel
- Look for "32-bit" or "64-bit" in the version number

**For custom applications:**
- In Task Manager, 32-bit apps show "(32 bit)" next to their name

### Can I install both?

Yes! You can have both 32-bit and 64-bit DuckDB ODBC drivers installed simultaneously:

- 32-bit: `C:\Program Files (x86)\DuckDB\duckdb_odbc.dll`
- 64-bit: `C:\Program Files\DuckDB\duckdb_odbc.dll`

Each architecture uses its own registry location and ODBC Administrator.

## References

- [DuckDB ODBC Documentation](https://duckdb.org/docs/stable/clients/odbc/windows)
- [GitHub Discussion: 32-bit ODBC Driver Request](https://github.com/duckdb/duckdb/discussions/12744)
- [duckdb-odbc Repository](https://github.com/duckdb/duckdb-odbc)

## Build Time

Approximate build times:
- Fast machine (16+ cores, SSD): 5-10 minutes
- Average machine (8 cores, SSD): 10-20 minutes
- Slower machine (4 cores, HDD): 20-30 minutes

The first build downloads and compiles all DuckDB dependencies, so it takes longer. Subsequent rebuilds are much faster.
