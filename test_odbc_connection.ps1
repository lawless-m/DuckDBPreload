# Test DuckDB ODBC Connection with PostgreSQL Scanner
# This script tests the 32-bit DuckDB ODBC driver and postgres_scanner extension

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "DuckDB ODBC Connection Test" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

$DSN = "DuckDB"

Write-Host "Step 1: Testing ODBC connection to DSN: $DSN" -ForegroundColor Yellow

try {
    # Create ODBC connection
    $connectionString = "DSN=$DSN"
    $connection = New-Object System.Data.Odbc.OdbcConnection($connectionString)

    Write-Host "Opening connection..." -ForegroundColor White
    $connection.Open()
    Write-Host "Success: Connection opened successfully!" -ForegroundColor Green
    Write-Host ""

    # Test 1: Basic DuckDB query
    Write-Host "Step 2: Testing basic DuckDB query..." -ForegroundColor Yellow
    $command = $connection.CreateCommand()
    $command.CommandText = "SELECT 'DuckDB is working!' AS test"
    $reader = $command.ExecuteReader()

    if ($reader.Read()) {
        $result = $reader.GetString(0)
        Write-Host "Success: Result = $result" -ForegroundColor Green
    }
    $reader.Close()
    Write-Host ""

    # Test 2: Check attached databases
    Write-Host "Step 3: Checking attached databases..." -ForegroundColor Yellow
    $sql = "SELECT database_name, type FROM duckdb_databases()"
    $command.CommandText = $sql
    $reader = $command.ExecuteReader()

    Write-Host "Attached databases:" -ForegroundColor White
    while ($reader.Read()) {
        $dbName = $reader.GetString(0)
        $dbType = $reader.GetString(1)
        Write-Host "  - $dbName ($dbType)" -ForegroundColor Cyan
    }
    $reader.Close()
    Write-Host ""

    # Test 3: Check if 'export' database exists
    Write-Host "Step 4: Checking for 'export' database..." -ForegroundColor Yellow
    $sql2 = "SELECT COUNT(*) FROM duckdb_databases() WHERE database_name = 'export'"
    $command.CommandText = $sql2
    $result = $command.ExecuteScalar()

    if ($result -eq 1) {
        Write-Host "Success: 'export' database is attached!" -ForegroundColor Green
    } else {
        Write-Host "ERROR: 'export' database NOT attached" -ForegroundColor Red
        Write-Host "  The ATTACH command in pg_auto_attach.sql likely failed" -ForegroundColor Yellow
    }
    Write-Host ""

    # Close connection
    $connection.Close()
    Write-Host "Connection closed." -ForegroundColor Gray

    Write-Host ""
    Write-Host "========================================" -ForegroundColor Cyan
    Write-Host "Test Complete!" -ForegroundColor Cyan
    Write-Host "========================================" -ForegroundColor Cyan

} catch {
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Red
    Write-Host "ERROR" -ForegroundColor Red
    Write-Host "========================================" -ForegroundColor Red
    Write-Host $_.Exception.Message -ForegroundColor Red
    Write-Host ""

    if ($connection -and $connection.State -eq 'Open') {
        $connection.Close()
    }
}

Write-Host ""
Read-Host "Press Enter to exit"
