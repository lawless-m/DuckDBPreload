/* Test program for FakeODBC driver using DSN-less connection */

#include <windows.h>
#include <sql.h>
#include <sqlext.h>
#include <stdio.h>

int main() {
    SQLHENV hEnv = NULL;
    SQLHDBC hDbc = NULL;
    SQLHSTMT hStmt = NULL;
    SQLRETURN ret;

    printf("========================================\n");
    printf("Testing FakeODBC Driver (DSN-less)\n");
    printf("========================================\n\n");

    /* Allocate environment handle */
    ret = SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &hEnv);
    if (ret != SQL_SUCCESS) {
        printf("ERROR: Failed to allocate environment handle\n");
        return 1;
    }

    /* Set ODBC version */
    SQLSetEnvAttr(hEnv, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, 0);

    /* Allocate connection handle */
    ret = SQLAllocHandle(SQL_HANDLE_DBC, hEnv, &hDbc);
    if (ret != SQL_SUCCESS) {
        printf("ERROR: Failed to allocate connection handle\n");
        return 1;
    }

    /* Connect using direct driver path */
    printf("Connecting directly to driver...\n");
    SQLWCHAR connStr[] = L"DRIVER={C:\\Users\\matthew.heath\\Git\\DuckDBPreload\\simple_odbc\\build\\Release\\simple_odbc.dll};DATABASE=:memory:";
    ret = SQLDriverConnectW(hDbc, NULL, connStr, SQL_NTS, NULL, 0, NULL, SQL_DRIVER_NOPROMPT);
    if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) {
        printf("ERROR: Connection failed\n");
        SQLWCHAR sqlState[6], message[256];
        SQLINTEGER nativeError;
        SQLSMALLINT msgLen;
        SQLGetDiagRecW(SQL_HANDLE_DBC, hDbc, 1, sqlState, &nativeError, message, 256, &msgLen);
        wprintf(L"SQLSTATE: %s\nMessage: %s\n", sqlState, message);
        return 1;
    }
    printf("Connected successfully!\n\n");

    /* Allocate statement handle */
    ret = SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);
    if (ret != SQL_SUCCESS) {
        printf("ERROR: Failed to allocate statement handle\n");
        return 1;
    }

    /* Execute the query (it will be ignored but we send the real one) */
    printf("Executing query...\n");
    SQLWCHAR query[] = L"SELECT ARC.arc_customer, Sum(slitemm.unall_amount), ARC.arc_credit_limit "
                       L"FROM export.scheme.AccountsReceivable_Customer ARC "
                       L"LEFT OUTER JOIN export.scheme.slitemm slitemm ON (slitemm.customer = ARC.arc_customer) "
                       L"GROUP BY ARC.arc_customer, ARC.arc_credit_limit";
    ret = SQLExecDirectW(hStmt, query, SQL_NTS);
    if (ret != SQL_SUCCESS) {
        printf("ERROR: Query execution failed\n");
        return 1;
    }
    printf("Query executed successfully!\n\n");

    /* Bind columns */
    char customer[9];
    double sum_amount, credit_limit;
    SQLLEN ind1, ind2, ind3;

    SQLBindCol(hStmt, 1, SQL_C_CHAR, customer, sizeof(customer), &ind1);
    SQLBindCol(hStmt, 2, SQL_C_DOUBLE, &sum_amount, sizeof(sum_amount), &ind2);
    SQLBindCol(hStmt, 3, SQL_C_DOUBLE, &credit_limit, sizeof(credit_limit), &ind3);

    /* Fetch and display rows */
    printf("Customer | Sum Amount  | Credit Limit\n");
    printf("---------|-------------|-------------\n");

    int row_count = 0;
    while (1) {
        ret = SQLFetch(hStmt);
        if (ret == SQL_NO_DATA) {
            break;
        }
        if (ret != SQL_SUCCESS) {
            printf("\nERROR: Fetch failed on row %d\n", row_count + 1);
            SQLWCHAR sqlState[6], message[256];
            SQLINTEGER nativeError;
            SQLSMALLINT msgLen;
            SQLGetDiagRecW(SQL_HANDLE_STMT, hStmt, 1, sqlState, &nativeError, message, 256, &msgLen);
            wprintf(L"SQLSTATE: %s\nMessage: %s\n", sqlState, message);
            break;
        }

        row_count++;
        customer[8] = '\0'; /* Ensure null termination */
        printf("%-8s | %11.2f | %12.2f\n", customer, sum_amount, credit_limit);
    }

    printf("\n");
    printf("========================================\n");
    printf("Total rows fetched: %d\n", row_count);
    printf("========================================\n");

    /* Cleanup */
    if (hStmt) SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    if (hDbc) {
        SQLDisconnect(hDbc);
        SQLFreeHandle(SQL_HANDLE_DBC, hDbc);
    }
    if (hEnv) SQLFreeHandle(SQL_HANDLE_ENV, hEnv);

    if (row_count == 16) {
        printf("\nSUCCESS! All 16 rows fetched without errors.\n");
        return 0;
    } else {
        printf("\nFAILED! Expected 16 rows, got %d\n", row_count);
        return 1;
    }
}
