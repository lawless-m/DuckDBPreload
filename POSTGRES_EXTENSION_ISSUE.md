# PostgreSQL Extension Issue - 32-bit Build

## The Problem

The postgres scanner extension is NOT included in our 32-bit ODBC driver build because:

1. It's not part of the core DuckDB source (unlike parquet, icu, json)
2. It needs to be downloaded at runtime via `INSTALL postgres;`
3. The download servers only provide **64-bit** extensions
4. Our driver is **32-bit** and cannot load 64-bit extensions

## Why This Happens

From the CMakeLists.txt (line 56), only these extensions are statically linked:
- core_functions
- parquet
- icu
- json

The postgres_scanner extension lives in a separate repository and would need to be:
1. Cloned from https://github.com/duckdb/postgres_scanner
2. Built as 32-bit
3. Statically linked into the ODBC driver

## Attempted Solutions That Don't Work

### ❌ Runtime INSTALL
```sql
INSTALL postgres;  -- Downloads 64-bit extension
LOAD postgres;     -- Fails: architecture mismatch
```

### ❌ Manual Extension File
Even if we download a .duckdb_extension file, it would be 64-bit.

## Possible Solutions

### Option 1: Use 64-bit Everything (RECOMMENDED)

**Pros:**
- Official binaries available
- postgres extension downloads automatically
- Well supported

**Cons:**
- Your application must be 64-bit
- Requires 64-bit ODBC

**Steps:**
1. Check if your application can run as 64-bit
2. Use official 64-bit DuckDB ODBC driver
3. Extensions work out of the box

### Option 2: Build postgres_scanner Extension as 32-bit (COMPLEX)

This requires building the entire DuckDB + postgres_scanner stack as 32-bit with static linking.

**Difficulty:** High
**Time:** Several hours
**Risk:** May not work due to dependencies

**Steps:**
1. Clone DuckDB core (not just ODBC)
2. Clone postgres_scanner extension
3. Configure to build both as 32-bit with static linking
4. Build unified library
5. Link into ODBC driver

I can attempt this if you want, but it's a significant undertaking.

### Option 3: Use Alternative Database Bridge (WORKAROUND)

Instead of using DuckDB's postgres scanner, use a different approach:

**A) Export PostgreSQL data to Parquet files**
- Use a scheduled job to export PostgreSQL tables to Parquet
- DuckDB reads Parquet natively (parquet extension IS included)
- Application queries DuckDB, which reads cached Parquet files

**B) Use PostgreSQL ODBC directly**
- Connect directly to PostgreSQL via its native 32-bit ODBC driver
- Skip DuckDB entirely for this use case

**C) Use DuckDB as cache layer only**
- Separate service dumps PostgreSQL to DuckDB file
- Application connects to DuckDB file (no postgres extension needed)

### Option 4: Build Full 32-bit DuckDB with Postgres Scanner Statically Linked

This is the "proper" solution but requires extensive build work:

1. Clone full DuckDB repository (not just ODBC)
2. Clone postgres_scanner extension into `extension/postgres_scanner/`
3. Modify CMakeLists.txt to include postgres scanner
4. Build entire DuckDB as 32-bit with postgres statically linked
5. Then build ODBC driver against this custom DuckDB

**Estimated time:** 4-8 hours
**Success probability:** Medium (dependency issues likely)

## My Recommendation

**What's your actual constraint?**

1. **If you can change the application to 64-bit:** Do that. It's by far the easiest path.

2. **If you must stay 32-bit:** Consider Option 3A (Parquet export bridge). This is much simpler than building a custom 32-bit postgres scanner.

3. **If you absolutely need 32-bit + live PostgreSQL querying:** I can attempt Option 4, but it will take significant time and may hit roadblocks.

## Questions for You

1. Why must the application be 32-bit? Is it truly locked to 32-bit, or is that just the current configuration?

2. How often does the PostgreSQL data change? If it's relatively static, a Parquet export approach might work well.

3. Is this for a legacy application that cannot be modified, or could you potentially use PostgreSQL ODBC directly?

Let me know which direction you'd like to go!

## References

- [DuckDB Building Extensions](https://duckdb.org/docs/stable/dev/building/building_extensions)
- [PostgreSQL Extension](https://duckdb.org/docs/stable/core_extensions/postgres)
- [postgres_scanner GitHub](https://github.com/duckdb/postgres_scanner)
