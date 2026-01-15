/* DUCKDB_CONNECTION_INIT_BELOW_MARKER */
-- This SQL runs on every ODBC connection
-- Note: allow_unsigned_extensions is set in the DSN registry configuration

-- Load the 32-bit postgres scanner extension from the deployment folder
LOAD '\\rivsts05\Software\Data Warehouse\DuckDB - 32bit - self compiled\postgres_scanner.duckdb_extension';

-- Attach the PostgreSQL database
ATTACH 'host=rivsprod01 port=5432 dbname=x3rocs user=exportmaster' AS export (TYPE postgres);

-- Create views that cast VARCHAR to CHAR(8) to match SQL Server's fixed-length CHAR type
-- This ensures the JOIN works correctly and the app gets the expected data types
CREATE OR REPLACE VIEW export.scheme.AccountsReceivable_Customer AS
SELECT
    CAST(arc_customer AS CHAR(8)) AS arc_customer,
    CAST(arc_credit_limit AS DOUBLE) AS arc_credit_limit
FROM export.scheme."AccountsReceivable_Customer";

CREATE OR REPLACE VIEW export.scheme.slitemm AS
SELECT
    CAST(customer AS CHAR(8)) AS customer,
    CAST(unall_amount AS DOUBLE) AS unall_amount
FROM export.scheme."slitemm";

