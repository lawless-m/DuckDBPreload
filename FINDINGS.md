# DuckDB ODBC Session Init Feature - Findings

## Summary

The duckdb-odbc driver already has a built-in feature called `session_init_sql_file` that can run SQL on every connection. This appears to solve the requirement without needing to build a custom extension.

## How It Works

### Configuration

The feature is configured via DSN settings (not connection strings):

- `session_init_sql_file` - Path to a SQL file (max 1MB)
- `session_init_sql_file_sha256` - Optional SHA256 hash for file integrity verification

**Important**: These options can ONLY be specified in DSN configuration (`.odbc.ini` or Windows registry), NOT in connection strings. This is enforced in [connect.cpp:69-75](duckdb-odbc/src/odbc_driver/connect/connect.cpp#L69-L75).

### SQL File Format

The SQL file can contain two sections separated by a marker:

```sql
-- Database-level SQL (runs only when database is created)
CREATE TABLE my_table(col1 int);

/* DUCKDB_CONNECTION_INIT_BELOW_MARKER */

-- Connection-level SQL (runs on EVERY connection)
INSTALL postgres;
LOAD postgres;
ATTACH 'host=... dbname=... user=... password=...' AS export (TYPE postgres);
```

If you only want connection-level SQL (which is what we need), put the marker at the start:

```sql
/* DUCKDB_CONNECTION_INIT_BELOW_MARKER */
INSTALL postgres;
LOAD postgres;
ATTACH 'host=myhost port=5432 dbname=mydb user=myuser password=mypass' AS export (TYPE postgres, SCHEMA 'scheme');
```

### Execution Flow

1. DSN configuration is read from `.odbc.ini` or Windows registry ([connect.cpp:115-142](duckdb-odbc/src/odbc_driver/connect/connect.cpp#L115-L142))
2. SQL file is read and validated ([session_init.cpp:40-82](duckdb-odbc/src/odbc_driver/connect/session_init.cpp#L40-L82))
3. Optional SHA256 verification ([session_init.cpp:59-70](duckdb-odbc/src/odbc_driver/connect/session_init.cpp#L59-L70))
4. File is split into db_init_sql and conn_init_sql sections ([session_init.cpp:72-81](duckdb-odbc/src/odbc_driver/connect/session_init.cpp#L72-L81))
5. SQL is executed during connection setup ([session_init.cpp:122-137](duckdb-odbc/src/odbc_driver/connect/session_init.cpp#L122-L137))
6. Connection returns SQL_SUCCESS_WITH_INFO with the init SQL content

## Solution for This Project

Instead of building a custom extension, we can use the existing feature:

### Option 1: Create a SQL File

Create a file `c:\path\to\pg_auto_attach.sql`:

```sql
/* DUCKDB_CONNECTION_INIT_BELOW_MARKER */
INSTALL postgres;
LOAD postgres;
ATTACH 'host=your_host port=5432 dbname=your_db user=your_user password=your_password' AS export (TYPE postgres, SCHEMA 'scheme');
```

### Option 2: Configure DSN

**Windows Registry approach:**

1. Open Registry Editor
2. Navigate to `HKEY_CURRENT_USER\Software\ODBC\ODBC.INI\YourDSNName` or `HKEY_LOCAL_MACHINE\...`
3. Add string values:
   - `session_init_sql_file` = `c:\path\to\pg_auto_attach.sql`
   - `session_init_sql_file_sha256` = (optional, for security)

**Unix .odbc.ini approach:**

```ini
[YourDSNName]
Driver=/path/to/duckdb_odbc.so
session_init_sql_file=/path/to/pg_auto_attach.sql
```

### Option 3: Test it works

Connect via ODBC and run:

```sql
SELECT * FROM export.scheme.AccountsReceivable_Customer
```

Should return data from PostgreSQL.

## Advantages of Using Existing Feature

1. No custom code needed
2. Already tested and production-ready (see [test_session_init.cpp](duckdb-odbc/test/tests/test_session_init.cpp))
3. Built-in error handling
4. SHA256 validation for security
5. Diagnostic messages on SQL_SUCCESS_WITH_INFO
6. No need to maintain a fork of duckdb-odbc

## Disadvantages

1. Credentials are in plaintext in the SQL file
2. File path must be accessible from the ODBC driver
3. Cannot be specified in connection string (only DSN)
4. Requires rebuilding the SQL file to change credentials

## Does This Solve the Original Problem?

**YES**, if:
- You can configure the DSN with `session_init_sql_file` pointing to a SQL file
- The SQL file is accessible to the ODBC driver at runtime
- You're okay with credentials in a file

**NO**, if:
- You need credentials embedded in the driver DLL itself
- You cannot configure DSN settings (only connection string)
- You need more complex initialization logic

## Next Steps

Should we:
1. Test the existing `session_init_sql_file` feature to see if it works?
2. Build a custom extension anyway (as originally planned)?
3. Something else?
