# Custom DuckDB ODBC Driver with Auto-Attach PostgreSQL

## Goal

Build a custom DuckDB ODBC driver for Windows that automatically attaches a PostgreSQL database as `export` on every connection, allowing existing SQL queries using three-part names like `export.scheme.TableName` to work unchanged.

## Background

We have an application with hardcoded SQL that uses SQL Server-style three-part naming:
```sql
SELECT * FROM export.scheme.AccountsReceivable_Customer
```

This doesn't work in PostgreSQL (two-part naming only), but DuckDB can handle it if we attach a PostgreSQL database with the alias `export`:
```sql
ATTACH 'host=... dbname=... user=... password=...' AS export (TYPE postgres);
```

The problem: we can only change the ODBC connection string, not the application SQL. We need this ATTACH to run automatically on every connection.

## Solution

Build a custom `duckdb_odbc.dll` with a statically linked extension that runs the ATTACH statement when loaded.

## Architecture

```
duckdb-odbc (fork)
└── builds against DuckDB with:
    └── pg_auto_attach extension (statically linked)
        └── on Load(): executes ATTACH statement
```

## Extension: pg_auto_attach

### Behaviour

On extension load:
1. Load the postgres extension (if not already loaded)
2. Execute the hardcoded ATTACH statement

### Hardcoded Values (to be filled in)

```cpp
// Connection details - EDIT THESE
const char* PG_HOST = "your_host";
const char* PG_PORT = "5432";
const char* PG_DATABASE = "your_database";
const char* PG_USER = "your_user";
const char* PG_PASSWORD = "your_password";
const char* PG_SCHEMA = "scheme";  // The schema to attach
```

### Core Code

```cpp
#define DUCKDB_EXTENSION_MAIN

#include "duckdb.hpp"
#include "duckdb/main/extension_util.hpp"

namespace duckdb {

static void LoadInternal(DatabaseInstance &instance) {
    // Connection details - hardcoded
    const std::string pg_host = "your_host";
    const std::string pg_port = "5432";  
    const std::string pg_database = "your_database";
    const std::string pg_user = "your_user";
    const std::string pg_password = "your_password";
    const std::string pg_schema = "scheme";

    Connection con(instance);
    
    // Ensure postgres extension is loaded
    con.Query("INSTALL postgres; LOAD postgres;");
    
    // Attach the PostgreSQL database as 'export'
    std::string attach_sql = 
        "ATTACH 'host=" + pg_host + 
        " port=" + pg_port +
        " dbname=" + pg_database + 
        " user=" + pg_user + 
        " password=" + pg_password + 
        "' AS export (TYPE postgres, SCHEMA '" + pg_schema + "')";
    
    auto result = con.Query(attach_sql);
    if (result->HasError()) {
        // Log error but don't crash - allows DuckDB to still work
        // Could write to a log file here if needed
    }
}

void PgAutoAttachExtension::Load(DuckDB &db) {
    LoadInternal(*db.instance);
}

std::string PgAutoAttachExtension::Name() {
    return "pg_auto_attach";
}

} // namespace duckdb

extern "C" {
DUCKDB_EXTENSION_API void pg_auto_attach_init(duckdb::DatabaseInstance &instance) {
    duckdb::DuckDB db(instance);
    db.LoadExtension<duckdb::PgAutoAttachExtension>();
}

DUCKDB_EXTENSION_API const char *pg_auto_attach_version() {
    return duckdb::DuckDB::LibraryVersion();
}
}
```

## Build Steps

### Prerequisites (Windows)

- Visual Studio 2019 or 2022 (Build Tools or full IDE)
- CMake 3.21+
- Git

### Step 1: Clone and set up

```powershell
git clone https://github.com/duckdb/duckdb-odbc.git
cd duckdb-odbc
git submodule update --init --recursive
```

### Step 2: Add the extension

Create the extension in the appropriate location within the build tree. The extension needs to be registered to build statically with the ODBC driver.

### Step 3: Build for Windows

```powershell
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release
```

### Step 4: Deploy

Replace the system's `duckdb_odbc.dll` with the newly built one, or register the new one as a separate DSN.

## Testing

1. Set up DSN pointing to the custom driver
2. Connect via ODBC
3. Run: `SELECT * FROM export.scheme.some_table`
4. Should return data from PostgreSQL

## Files to Create

- `pg_auto_attach/pg_auto_attach_extension.cpp` - main extension code
- `pg_auto_attach/pg_auto_attach_extension.hpp` - header
- `pg_auto_attach/CMakeLists.txt` - build config
- Modifications to parent CMakeLists.txt to include the extension

## Notes

- The postgres extension must be available (either bundled or auto-downloaded)
- Error handling is minimal - extension logs failures but doesn't crash DuckDB
- Credentials are hardcoded - rebuild required to change them
- This is Windows x64 only (match your target environment)

## Future Improvements (not for v1)

- Read credentials from a config file
- Support multiple database attachments
- Add logging for debugging
