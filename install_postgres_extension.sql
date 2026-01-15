-- One-time installation of the postgres extension
-- Run this ONCE before using the ODBC connection

INSTALL postgres;

-- Verify it was installed
SELECT * FROM duckdb_extensions() WHERE extension_name = 'postgres';
