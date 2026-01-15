# Test the actual query against PostgreSQL via DuckDB
# This is the real query the application will run

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Testing Actual Query" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

$DSN = "DuckDB"

try {
    # Create ODBC connection
    $connectionString = "DSN=$DSN"
    $connection = New-Object System.Data.Odbc.OdbcConnection($connectionString)

    Write-Host "Opening connection..." -ForegroundColor Yellow
    $connection.Open()
    Write-Host "Success: Connection opened!" -ForegroundColor Green
    Write-Host ""

    # Run the actual query
    Write-Host "Running query..." -ForegroundColor Yellow
    Write-Host "SELECT ARC.arc_customer, Sum(slitemm.unall_amount), ARC.arc_credit_limit" -ForegroundColor Gray
    Write-Host "FROM export.scheme.AccountsReceivable_Customer ARC" -ForegroundColor Gray
    Write-Host "LEFT OUTER JOIN export.scheme.slitemm slitemm ON (slitemm.customer = ARC.arc_customer)" -ForegroundColor Gray
    Write-Host "GROUP BY ARC.arc_customer, ARC.arc_credit_limit;" -ForegroundColor Gray
    Write-Host ""

    $command = $connection.CreateCommand()
    $command.CommandText = @"
SELECT ARC.arc_customer, Sum(slitemm.unall_amount), ARC.arc_credit_limit
FROM export.scheme.AccountsReceivable_Customer ARC
LEFT OUTER JOIN export.scheme.slitemm slitemm ON (slitemm.customer = ARC.arc_customer)
GROUP BY ARC.arc_customer, ARC.arc_credit_limit
"@

    $startTime = Get-Date
    $reader = $command.ExecuteReader()
    $endTime = Get-Date
    $duration = ($endTime - $startTime).TotalSeconds

    Write-Host "Query executed successfully in $duration seconds!" -ForegroundColor Green
    Write-Host ""
    Write-Host "First 10 rows:" -ForegroundColor Yellow
    Write-Host "Customer | Total Amount | Credit Limit" -ForegroundColor White
    Write-Host "---------|--------------|-------------" -ForegroundColor White

    $rowCount = 0
    while ($reader.Read() -and $rowCount -lt 10) {
        $customer = if ($reader.IsDBNull(0)) { "NULL" } else { $reader.GetValue(0) }
        $amount = if ($reader.IsDBNull(1)) { "NULL" } else { $reader.GetValue(1) }
        $creditLimit = if ($reader.IsDBNull(2)) { "NULL" } else { $reader.GetValue(2) }
        Write-Host "$customer | $amount | $creditLimit" -ForegroundColor Cyan
        $rowCount++
    }

    # Count remaining rows
    while ($reader.Read()) {
        $rowCount++
    }

    $reader.Close()

    Write-Host ""
    Write-Host "Total rows returned: $rowCount" -ForegroundColor Green

    # Close connection
    $connection.Close()
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Green
    Write-Host "SUCCESS!" -ForegroundColor Green
    Write-Host "========================================" -ForegroundColor Green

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
