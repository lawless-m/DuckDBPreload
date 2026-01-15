# DuckDB ODBC with PostgreSQL Auto-Attach - Deployment Guide

## Overview

This solution uses DuckDB's built-in `session_init_sql_file` feature to automatically attach a PostgreSQL database on every ODBC connection, enabling SQL queries with three-part names like `export.scheme.TableName`.

## Files

| File | Purpose |
|------|---------|
| `pg_auto_attach.sql` | SQL initialization file that runs on every connection |
| `setup_duckdb_dsn.reg` | Windows Registry file to configure the ODBC DSN |
| `DEPLOYMENT.md` | This file |

## Prerequisites

1. DuckDB ODBC driver installed on Windows
   - Download from: https://github.com/duckdb/duckdb/releases
   - Typical install location: `C:\Program Files\DuckDB\duckdb_odbc.dll`

2. PostgreSQL database accessible from the client machine
   - Network connectivity required
   - User credentials with appropriate permissions

## Installation Steps

### Step 1: Configure PostgreSQL Connection

Edit `pg_auto_attach.sql` and update the connection string:

```sql
ATTACH 'host=your_host port=5432 dbname=your_database user=your_user password=your_password' AS export (TYPE postgres, SCHEMA 'scheme');
```

Replace:
- `your_host` - PostgreSQL server hostname or IP
- `5432` - PostgreSQL port (default is 5432)
- `your_database` - Database name
- `your_user` - PostgreSQL username
- `your_password` - PostgreSQL password
- `scheme` - The PostgreSQL schema to attach (adjust if needed)

**Security Note**: This file contains credentials in plaintext. Protect it with appropriate file system permissions.

### Step 2: Update Registry File Paths

Edit `setup_duckdb_dsn.reg` and verify/update these paths:

```reg
"Driver"="C:\\Program Files\\DuckDB\\duckdb_odbc.dll"
"session_init_sql_file"="C:\\Users\\matthew.heath\\Git\\DuckDBPreload\\pg_auto_attach.sql"
```

**Important**:
- Backslashes must be doubled in .reg files
- Use absolute paths
- Ensure the DuckDB driver path matches your installation

### Step 3: Import Registry Settings

1. Double-click `setup_duckdb_dsn.reg`
2. Click "Yes" when prompted "Are you sure you want to continue?"
3. Click "OK" on the success message

This creates a DSN named "DuckDB" in your user ODBC configuration.

### Step 4: Verify Installation

Open ODBC Data Source Administrator:
1. Press `Win + R`
2. Type `odbcad32.exe`
3. Click "User DSN" tab
4. You should see "DuckDB" in the list

**Note**: The `session_init_sql_file` setting won't appear in the GUI, but it's configured in the registry.

## Testing

### Test 1: Basic Connection

Use any ODBC client (Excel, PowerBI, custom application):

```
Connection String: DSN=DuckDB
```

### Test 2: Query PostgreSQL Data

Once connected, run:

```sql
SELECT * FROM export.scheme.AccountsReceivable_Customer;
```

This should return data from your PostgreSQL database.

### Test 3: Verify Attachment

Run this to see attached databases:

```sql
SELECT * FROM duckdb_databases();
```

You should see the `export` database listed.

## Troubleshooting

### Error: "Specified session init SQL file not found"

**Cause**: The path in `session_init_sql_file` is incorrect or inaccessible.

**Solution**:
- Verify the path in the registry: `HKEY_CURRENT_USER\SOFTWARE\ODBC\ODBC.INI\DuckDB`
- Check that `pg_auto_attach.sql` exists at that location
- Use absolute paths, not relative paths

### Error: "Connection init error" or "ATTACH failed"

**Cause**: PostgreSQL connection details are incorrect.

**Solution**:
- Verify PostgreSQL is accessible (test with `psql` or pgAdmin)
- Check hostname, port, credentials in `pg_auto_attach.sql`
- Verify network connectivity and firewall rules
- Ensure the user has appropriate PostgreSQL permissions

### Error: "No tables found" or "Catalog Error"

**Cause**: The schema name might be incorrect or empty.

**Solution**:
- Check the schema name in the ATTACH statement
- Try removing the `SCHEMA 'scheme'` parameter to attach all schemas
- Verify the schema exists in PostgreSQL

### SQL Returns Empty Results

**Cause**: The application might not be using the configured DSN.

**Solution**:
- Verify the connection string includes `DSN=DuckDB`
- Check application ODBC configuration
- Enable ODBC tracing to see what's being executed

## Advanced Configuration

### Using SHA256 Verification

To prevent tampering with the SQL file:

1. Generate SHA256 hash of `pg_auto_attach.sql`:
   ```powershell
   Get-FileHash -Algorithm SHA256 pg_auto_attach.sql
   ```

2. Add to registry file:
   ```reg
   "session_init_sql_file_sha256"="<hash_value>"
   ```

3. The driver will verify the file hash on every connection

### Different Database Files

To use a persistent database file instead of `:memory:`:

1. Edit the registry entry:
   ```reg
   "Database"="C:\\path\\to\\your\\database.duckdb"
   ```

2. Database-level SQL (before the marker) will run once when created
3. Connection-level SQL (after the marker) runs on every connection

### Multiple Schema Attachment

To attach multiple PostgreSQL schemas or tables:

```sql
/* DUCKDB_CONNECTION_INIT_BELOW_MARKER */
INSTALL postgres;
LOAD postgres;

ATTACH 'host=server1 dbname=db1 user=user1 password=pass1' AS export (TYPE postgres, SCHEMA 'scheme');
ATTACH 'host=server2 dbname=db2 user=user2 password=pass2' AS another (TYPE postgres);
```

## Security Considerations

1. **Credential Storage**: Credentials are stored in plaintext in `pg_auto_attach.sql`
   - Use file system permissions to restrict access
   - Consider network-level security (VPN, firewall rules)
   - Use dedicated PostgreSQL accounts with minimal permissions

2. **Registry Settings**: Any user can read `HKEY_CURRENT_USER` registry keys
   - The SQL file path is visible, but not the contents
   - Use `HKEY_LOCAL_MACHINE` for system-wide DSNs (requires admin)

3. **SHA256 Verification**: Prevents unauthorized modification of the SQL file
   - Recommended for production deployments
   - Must update hash whenever SQL file changes

## Uninstallation

To remove the DuckDB DSN:

1. Option A: Use ODBC Administrator
   - Open `odbcad32.exe`
   - Select "DuckDB" DSN
   - Click "Remove"

2. Option B: Create `remove_duckdb_dsn.reg`:
   ```reg
   Windows Registry Editor Version 5.00

   [-HKEY_CURRENT_USER\SOFTWARE\ODBC\ODBC.INI\DuckDB]

   [HKEY_CURRENT_USER\SOFTWARE\ODBC\ODBC.INI\ODBC Data Sources]
   "DuckDB"=-
   ```

3. Delete `pg_auto_attach.sql` if no longer needed

## Support and Resources

- DuckDB Documentation: https://duckdb.org/docs/
- DuckDB ODBC: https://duckdb.org/docs/api/odbc/overview
- PostgreSQL Extension: https://duckdb.org/docs/extensions/postgres_scanner
- Session Init Feature: See `duckdb-odbc/test/tests/test_session_init.cpp` for examples
