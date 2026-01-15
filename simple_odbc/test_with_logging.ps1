# Enable ODBC Tracing
$regPath = "HKLM:\SOFTWARE\ODBC\ODBC.INI\ODBC"
Set-ItemProperty -Path $regPath -Name "Trace" -Value 1 -Type DWord -Force
Set-ItemProperty -Path $regPath -Name "TraceFile" -Value "C:\tmp\SQL.LOG" -Type String -Force

Write-Host "ODBC Tracing enabled to C:\tmp\SQL.LOG"
Write-Host ""
Write-Host "Testing FakeODBC driver..."
Write-Host ""

# Clear existing log
if (Test-Path "C:\tmp\SQL.LOG") {
    Remove-Item "C:\tmp\SQL.LOG" -Force
}

# Test the connection
try {
    $connString = "DSN=FakeODBC"
    $conn = New-Object System.Data.Odbc.OdbcConnection($connString)
    $conn.Open()

    Write-Host "Connection successful!"

    $cmd = $conn.CreateCommand()
    $cmd.CommandText = "SELECT arc_customer, sum_amount, arc_credit_limit FROM dummy"

    $reader = $cmd.ExecuteReader()

    $rowCount = 0
    Write-Host ""
    Write-Host "Customer | Sum Amount  | Credit Limit"
    Write-Host "---------|-------------|-------------"

    while ($reader.Read()) {
        $rowCount++
        $customer = $reader.GetString(0)
        $sum = $reader.GetDouble(1)
        $credit = $reader.GetDouble(2)
        Write-Host ("{0,-8} | {1,11:N2} | {2,12:N2}" -f $customer, $sum, $credit)
    }

    $reader.Close()
    $conn.Close()

    Write-Host ""
    Write-Host "========================================"
    Write-Host "SUCCESS! Total rows fetched: $rowCount"
    Write-Host "========================================"

} catch {
    Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
    Write-Host ""
    Write-Host "Check C:\tmp\SQL.LOG for details"
}

Write-Host ""
Write-Host "Press any key to continue..."
$null = $Host.UI.RawUI.ReadKey("NoEcho,IncludeKeyDown")
