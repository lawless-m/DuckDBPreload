/* DUCKDB_CONNECTION_INIT_BELOW_MARKER */
-- This SQL runs on every ODBC connection
-- Note: allow_unsigned_extensions is set in the DSN registry configuration

-- Create a log table to help debug
CREATE TEMP TABLE connection_log (step TEXT, status TEXT, timestamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP);

-- Log: Starting
INSERT INTO connection_log (step, status) VALUES ('start', 'ok');

-- Load the 32-bit postgres scanner extension from the deployment folder
LOAD '\\rivsts05\Software\Data Warehouse\DuckDB - 32bit - self compiled\postgres_scanner.duckdb_extension';

-- Log: Extension loaded
INSERT INTO connection_log (step, status) VALUES ('extension_loaded', 'ok');

-- Attach the PostgreSQL database
ATTACH 'host=rivsprod01 port=5432 dbname=x3rocs user=exportmaster' AS export (TYPE postgres);

-- Log: Database attached
INSERT INTO connection_log (step, status) VALUES ('database_attached', 'ok');

-- Test query to verify it works
-- SELECT COUNT(*) FROM export.scheme.AccountsReceivable_Customer;

-- Log: Complete
INSERT INTO connection_log (step, status) VALUES ('complete', 'ok');
