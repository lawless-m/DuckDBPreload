# Final Steps to Deploy 32-bit DuckDB ODBC with PostgreSQL Scanner

## What We Built

✅ **32-bit DuckDB ODBC driver** (duckdb_odbc.dll)
✅ **32-bit postgres_scanner extension** (postgres_scanner.duckdb_extension)
✅ **32-bit OpenSSL DLLs** (libcrypto-3.dll, libssl-3.dll)

All deployed to: `\\rivsts05\Software\Data Warehouse\DuckDB - 32bit - self compiled\`

## Installation Steps

### Step 1: Import Registry Settings (Requires Admin)

**Option A: Double-click the .reg file**
1. Right-click `setup_duckdb_dsn.reg`
2. Select "Run as administrator"
3. Click "Yes" to confirm

**Option B: Command line**
```cmd
reg import "c:\Users\matthew.heath\Git\DuckDBPreload\setup_duckdb_dsn.reg"
```

This configures a System DSN named "DuckDB" that points to:
- Driver: `\\rivsts05\Software\Data Warehouse\DuckDB - 32bit - self compiled\duckdb_odbc.dll`
- Init SQL: `c:\Users\matthew.heath\Git\DuckDBPreload\pg_auto_attach.sql`

### Step 2: Verify DSN Registration

Open 32-bit ODBC Administrator:
```
C:\Windows\SysWOW64\odbcad32.exe
```

Go to "System DSN" tab and verify "DuckDB" is listed.

### Step 3: Test the Connection

Run the test script (32-bit PowerShell):
```powershell
C:\Windows\SysWOW64\WindowsPowerShell\v1.0\powershell.exe -ExecutionPolicy Bypass -File "c:\Users\matthew.heath\Git\DuckDBPreload\test_odbc_connection.ps1"
```

Expected output:
- ✓ Connection opened successfully
- ✓ Basic DuckDB query works
- ✓ Attached databases shows "export (postgres)"
- ✓ 'export' database is attached

### Step 4: Test from Your Application

Your application should now be able to:
1. Connect using `DSN=DuckDB`
2. Query PostgreSQL tables using three-part names: `export.scheme.TableName`

Example:
```sql
SELECT * FROM export.scheme.AccountsReceivable_Customer
```

## How It Works

1. **Application connects** via ODBC using `DSN=DuckDB`
2. **DuckDB ODBC driver loads** from network share
3. **session_init_sql_file runs** (`pg_auto_attach.sql`):
   - Loads `postgres_scanner.duckdb_extension` from network share
   - Executes `ATTACH` to connect to PostgreSQL
4. **Application queries** using `export.scheme.TableName` syntax
5. **DuckDB routes queries** to PostgreSQL via the postgres scanner

## Files Reference

| File | Location | Purpose |
|------|----------|---------|
| `duckdb_odbc.dll` | `\\rivsts05\...\` | 32-bit ODBC driver |
| `postgres_scanner.duckdb_extension` | `\\rivsts05\...\` | 32-bit PostgreSQL scanner |
| `libcrypto-3.dll` | `\\rivsts05\...\` | OpenSSL crypto library |
| `libssl-3.dll` | `\\rivsts05\...\` | OpenSSL SSL library |
| `pg_auto_attach.sql` | `c:\Users\matthew.heath\...\` | Init SQL script |
| `setup_duckdb_dsn.reg` | `c:\Users\matthew.heath\...\` | Registry configuration |

## Troubleshooting

### "The specified DSN contains an architecture mismatch"

**Cause**: Your application is 64-bit but connecting to a 32-bit DSN (or vice versa).

**Solution**: Verify your application is 32-bit. In Task Manager, 32-bit apps show "(32 bit)" next to their name.

### "Extension postgres_scanner could not be loaded"

**Possible causes**:
1. Network path inaccessible
2. OpenSSL DLLs missing
3. Permission issue

**Solution**: Verify all DLLs are in the same folder and accessible via the network path.

### "'export' database NOT attached"

**Possible causes**:
1. PostgreSQL connection details incorrect
2. Network connectivity to rivsprod01
3. User 'exportmaster' lacks permissions

**Solution**:
- Test PostgreSQL connectivity separately
- Check firewall rules for port 5432
- Verify PostgreSQL user permissions

### "No database connection found"

**Cause**: The `session_init_sql_file` didn't execute or failed.

**Solution**:
- Verify `pg_auto_attach.sql` path in registry is correct
- Check file permissions
- Look for errors in ODBC trace log

## Enabling ODBC Tracing (for debugging)

1. Open 32-bit ODBC Administrator: `C:\Windows\SysWOW64\odbcad32.exe`
2. Go to "Tracing" tab
3. Click "Start Tracing Now"
4. Reproduce the issue
5. Click "Stop Tracing Now"
6. Check the log file for errors

## Network Share Permissions

The computer/service account running your application needs:
- **Read** access to `\\rivsts05\Software\Data Warehouse\DuckDB - 32bit - self compiled\`
- All files: `duckdb_odbc.dll`, `postgres_scanner.duckdb_extension`, `libcrypto-3.dll`, `libssl-3.dll`

## Next Steps if It Still Doesn't Work

If the test script fails, please provide:
1. The exact error message
2. Output from the test script
3. Whether you can access the network share manually
4. ODBC trace log (if enabled)

Then we can debug further!
