/* Simple ODBC driver with CSV data source */

#include <windows.h>
#include <sql.h>
#include <sqlext.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DATA_FILE "\\\\rivsts05\\Software\\RocsMiddleware\\CreditStatus\\ODBC\\credit_data.csv"
#define MAX_ROWS 10000

/* Debug logging */
static void debug_log(const char *msg) {
    FILE *f = fopen("C:\\tmp\\simple_odbc_debug.log", "a");
    if (f) {
        fprintf(f, "%s\n", msg);
        fclose(f);
    }
}

/* Data structure */
typedef struct {
    char customer[9];      /* CHAR(8) + null terminator */
    double sum_amount;     /* DOUBLE */
    double credit_limit;   /* DOUBLE */
} RowData;

/* Global data storage - loaded from CSV on first query */
static RowData *data_rows = NULL;
static int num_data_rows = 0;
static int data_loaded = 0;

/* Load data from CSV file */
static void load_data_from_csv(void) {
    FILE *f;
    char line[512];
    int row_count = 0;

    if (data_loaded) return;

    debug_log("Loading data from CSV...");

    /* Allocate memory for rows */
    data_rows = (RowData*)malloc(MAX_ROWS * sizeof(RowData));
    if (!data_rows) {
        debug_log("ERROR: Failed to allocate memory for data");
        return;
    }

    f = fopen(DATA_FILE, "r");
    if (!f) {
        char buf[256];
        sprintf(buf, "WARNING: Could not open %s, using empty dataset", DATA_FILE);
        debug_log(buf);
        num_data_rows = 0;
        data_loaded = 1;
        return;
    }

    /* Read CSV file: customer,sum_amount,credit_limit */
    while (fgets(line, sizeof(line), f) && row_count < MAX_ROWS) {
        char customer_raw[256];
        double sum_amt, credit_lim;

        /* Parse CSV line */
        if (sscanf(line, "%255[^,],%lf,%lf", customer_raw, &sum_amt, &credit_lim) == 3) {
            /* Pad/truncate customer to CHAR(8) with spaces */
            int len = strlen(customer_raw);
            int i;
            for (i = 0; i < 8; i++) {
                if (i < len) {
                    data_rows[row_count].customer[i] = customer_raw[i];
                } else {
                    data_rows[row_count].customer[i] = ' ';
                }
            }
            data_rows[row_count].customer[8] = '\0';

            data_rows[row_count].sum_amount = sum_amt;
            data_rows[row_count].credit_limit = credit_lim;
            row_count++;
        }
    }

    fclose(f);
    num_data_rows = row_count;
    data_loaded = 1;

    char buf[256];
    sprintf(buf, "Loaded %d rows from CSV", num_data_rows);
    debug_log(buf);
}

#define NUM_ROWS num_data_rows
#define test_data data_rows

/* Connection and statement structures */
typedef struct {
    SQLINTEGER magic;
    char error_msg[512];
} Connection;

typedef struct {
    SQLINTEGER magic;
    Connection *conn;
    int current_row;
    char error_msg[512];
    SQLPOINTER bind_buffers[4];  /* Index 0 unused, 1-3 for columns */
    SQLLEN *bind_indicators[4];
    SQLULEN *row_bind_offset_ptr;  /* SQL_ATTR_ROW_BIND_OFFSET_PTR */
    SQLULEN row_bind_type;         /* SQL_ATTR_ROW_BIND_TYPE */
} Statement;

#define CONN_MAGIC 0x434F4E4E
#define STMT_MAGIC 0x53544D54

/* DLL Entry Point */
BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        debug_log("========== DLL_PROCESS_ATTACH ==========");
        char buf[512];
        GetModuleFileNameA(hinstDLL, buf, sizeof(buf));
        debug_log(buf);
    }
    return TRUE;
}

/* SQLAllocHandle */
SQLRETURN SQL_API SQLAllocHandle(
    SQLSMALLINT HandleType,
    SQLHANDLE InputHandle,
    SQLHANDLE *OutputHandle)
{
    if (HandleType == SQL_HANDLE_ENV) {
        debug_log("SQLAllocHandle: ENV");
        *OutputHandle = (SQLHANDLE)1; /* Dummy environment handle */
        return SQL_SUCCESS;
    }
    else if (HandleType == SQL_HANDLE_DBC) {
        debug_log("SQLAllocHandle: DBC");
        Connection *conn = (Connection*)malloc(sizeof(Connection));
        if (!conn) return SQL_ERROR;
        memset(conn, 0, sizeof(Connection));
        conn->magic = CONN_MAGIC;
        *OutputHandle = (SQLHANDLE)conn;
        char buf[256];
        sprintf(buf, "SQLAllocHandle: DBC created at %p, magic=%08X", conn, conn->magic);
        debug_log(buf);
        return SQL_SUCCESS;
    }
    else if (HandleType == SQL_HANDLE_STMT) {
        Connection *conn = (Connection*)InputHandle;
        char buf[256];
        sprintf(buf, "SQLAllocHandle: STMT, conn=%p", conn);
        debug_log(buf);

        if (!conn) {
            debug_log("SQLAllocHandle: STMT - conn is NULL!");
            return SQL_ERROR;
        }

        sprintf(buf, "SQLAllocHandle: STMT, conn->magic=%08X (expected %08X)",
                conn->magic, CONN_MAGIC);
        debug_log(buf);

        if (conn->magic != CONN_MAGIC) {
            debug_log("SQLAllocHandle: STMT - magic mismatch!");
            return SQL_ERROR;
        }

        Statement *stmt = (Statement*)malloc(sizeof(Statement));
        if (!stmt) return SQL_ERROR;
        memset(stmt, 0, sizeof(Statement));
        stmt->magic = STMT_MAGIC;
        stmt->conn = conn;
        stmt->current_row = -1;
        *OutputHandle = (SQLHANDLE)stmt;
        debug_log("SQLAllocHandle: STMT created successfully");
        return SQL_SUCCESS;
    }
    return SQL_ERROR;
}

/* SQLConnect - ANSI version */
SQLRETURN SQL_API SQLConnect(
    SQLHDBC hdbc,
    SQLCHAR *szDSN,
    SQLSMALLINT cchDSN,
    SQLCHAR *szUID,
    SQLSMALLINT cchUID,
    SQLCHAR *szAuthStr,
    SQLSMALLINT cchAuthStr)
{
    debug_log("SQLConnect: called (ANSI)");
    Connection *conn = (Connection*)hdbc;
    char buf[256];
    sprintf(buf, "SQLConnect: conn=%p", conn);
    debug_log(buf);

    if (!conn) {
        debug_log("SQLConnect: conn is NULL!");
        return SQL_ERROR;
    }

    sprintf(buf, "SQLConnect: conn->magic=%08X (expected %08X)",
            conn->magic, CONN_MAGIC);
    debug_log(buf);

    if (conn->magic != CONN_MAGIC) {
        debug_log("SQLConnect: magic mismatch!");
        return SQL_ERROR;
    }

    /* Connection always succeeds */
    debug_log("SQLConnect: returning SQL_SUCCESS");
    return SQL_SUCCESS;
}

/* SQLDriverConnect - ANSI version */
SQLRETURN SQL_API SQLDriverConnect(
    SQLHDBC hdbc,
    SQLHWND hwnd,
    SQLCHAR *szConnStrIn,
    SQLSMALLINT cchConnStrIn,
    SQLCHAR *szConnStrOut,
    SQLSMALLINT cchConnStrOutMax,
    SQLSMALLINT *pcchConnStrOut,
    SQLUSMALLINT fDriverCompletion)
{
    debug_log("SQLDriverConnect: called (ANSI)");
    Connection *conn = (Connection*)hdbc;
    char buf[256];
    sprintf(buf, "SQLDriverConnect: conn=%p", conn);
    debug_log(buf);

    if (!conn) {
        debug_log("SQLDriverConnect: conn is NULL!");
        return SQL_ERROR;
    }

    sprintf(buf, "SQLDriverConnect: conn->magic=%08X (expected %08X)",
            conn->magic, CONN_MAGIC);
    debug_log(buf);

    if (conn->magic != CONN_MAGIC) {
        debug_log("SQLDriverConnect: magic mismatch!");
        return SQL_ERROR;
    }

    /* Connection always succeeds */
    debug_log("SQLDriverConnect: returning SQL_SUCCESS");
    return SQL_SUCCESS;
}

/* SQLDriverConnectW */
SQLRETURN SQL_API SQLDriverConnectW(
    SQLHDBC hdbc,
    SQLHWND hwnd,
    SQLWCHAR *szConnStrIn,
    SQLSMALLINT cchConnStrIn,
    SQLWCHAR *szConnStrOut,
    SQLSMALLINT cchConnStrOutMax,
    SQLSMALLINT *pcchConnStrOut,
    SQLUSMALLINT fDriverCompletion)
{
    debug_log("SQLDriverConnectW: called");
    Connection *conn = (Connection*)hdbc;
    char buf[256];
    sprintf(buf, "SQLDriverConnectW: conn=%p", conn);
    debug_log(buf);

    if (!conn) {
        debug_log("SQLDriverConnectW: conn is NULL!");
        return SQL_ERROR;
    }

    sprintf(buf, "SQLDriverConnectW: conn->magic=%08X (expected %08X)",
            conn->magic, CONN_MAGIC);
    debug_log(buf);

    if (conn->magic != CONN_MAGIC) {
        debug_log("SQLDriverConnectW: magic mismatch!");
        return SQL_ERROR;
    }

    /* Connection always succeeds - no actual database */
    debug_log("SQLDriverConnectW: returning SQL_SUCCESS");
    return SQL_SUCCESS;
}

/* SQLExecDirect - ANSI version */
SQLRETURN SQL_API SQLExecDirect(
    SQLHSTMT hstmt,
    SQLCHAR *szSqlStr,
    SQLINTEGER cchSqlStr)
{
    debug_log("SQLExecDirect: called (ANSI)");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) {
        debug_log("SQLExecDirect: bad magic!");
        return SQL_ERROR;
    }

    /* Load data from CSV if not already loaded */
    load_data_from_csv();

    /* Reset cursor to start */
    stmt->current_row = -1;
    debug_log("SQLExecDirect: returning SQL_SUCCESS");

    return SQL_SUCCESS;
}

/* SQLExecDirectW - Accept any SQL, return CSV data */
SQLRETURN SQL_API SQLExecDirectW(
    SQLHSTMT hstmt,
    SQLWCHAR *szSqlStr,
    SQLINTEGER cchSqlStr)
{
    debug_log("SQLExecDirectW: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Load data from CSV if not already loaded */
    load_data_from_csv();

    /* Reset cursor to start */
    stmt->current_row = -1;

    return SQL_SUCCESS;
}

/* SQLNumResultCols */
SQLRETURN SQL_API SQLNumResultCols(
    SQLHSTMT hstmt,
    SQLSMALLINT *pccol)
{
    debug_log("SQLNumResultCols: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) {
        debug_log("SQLNumResultCols: bad magic!");
        return SQL_ERROR;
    }

    *pccol = 3; /* Always 3 columns */
    debug_log("SQLNumResultCols: returning 3 columns");
    return SQL_SUCCESS;
}

/* SQLDescribeCol - ANSI version */
SQLRETURN SQL_API SQLDescribeCol(
    SQLHSTMT hstmt,
    SQLUSMALLINT icol,
    SQLCHAR *szColName,
    SQLSMALLINT cchColNameMax,
    SQLSMALLINT *pcchColName,
    SQLSMALLINT *pfSqlType,
    SQLULEN *pcbColDef,
    SQLSMALLINT *pibScale,
    SQLSMALLINT *pfNullable)
{
    char buf[64];
    sprintf(buf, "SQLDescribeCol: called (ANSI) for column %d", icol);
    debug_log(buf);

    if (icol == 1) {
        /* arc_customer - CHAR(8) */
        if (szColName && cchColNameMax > 0) {
            strncpy((char*)szColName, "arc_customer", cchColNameMax);
            szColName[cchColNameMax-1] = '\0';
        }
        if (pcchColName) *pcchColName = 12;
        if (pfSqlType) {
            *pfSqlType = SQL_CHAR;
            sprintf(buf, "SQLDescribeCol: col1 type=SQL_CHAR (%d)", SQL_CHAR);
            debug_log(buf);
        }
        if (pcbColDef) *pcbColDef = 8;
        if (pibScale) *pibScale = 0;
        if (pfNullable) *pfNullable = SQL_NO_NULLS;
    }
    else if (icol == 2) {
        /* sum_amount - DOUBLE */
        if (szColName && cchColNameMax > 0) {
            strncpy((char*)szColName, "sum_amount", cchColNameMax);
            szColName[cchColNameMax-1] = '\0';
        }
        if (pcchColName) *pcchColName = 10;
        if (pfSqlType) *pfSqlType = SQL_DOUBLE;
        if (pcbColDef) *pcbColDef = 15;
        if (pibScale) *pibScale = 0;
        if (pfNullable) *pfNullable = SQL_NULLABLE;
    }
    else if (icol == 3) {
        /* arc_credit_limit - DOUBLE */
        if (szColName && cchColNameMax > 0) {
            strncpy((char*)szColName, "arc_credit_limit", cchColNameMax);
            szColName[cchColNameMax-1] = '\0';
        }
        if (pcchColName) *pcchColName = 16;
        if (pfSqlType) *pfSqlType = SQL_DOUBLE;
        if (pcbColDef) *pcbColDef = 15;
        if (pibScale) *pibScale = 0;
        if (pfNullable) *pfNullable = SQL_NO_NULLS;
    }

    debug_log("SQLDescribeCol: returning SQL_SUCCESS");
    return SQL_SUCCESS;
}

/* SQLDescribeColW */
SQLRETURN SQL_API SQLDescribeColW(
    SQLHSTMT hstmt,
    SQLUSMALLINT icol,
    SQLWCHAR *szColName,
    SQLSMALLINT cchColNameMax,
    SQLSMALLINT *pcchColName,
    SQLSMALLINT *pfSqlType,
    SQLULEN *pcbColDef,
    SQLSMALLINT *pibScale,
    SQLSMALLINT *pfNullable)
{
    debug_log("SQLDescribeColW: called");
    if (icol == 1) {
        /* arc_customer - CHAR(8) */
        *pfSqlType = SQL_CHAR;
        *pcbColDef = 8;
        *pibScale = 0;
        *pfNullable = SQL_NO_NULLS;
    }
    else if (icol == 2) {
        /* sum_amount - DOUBLE */
        *pfSqlType = SQL_DOUBLE;
        *pcbColDef = 15;
        *pibScale = 0;
        *pfNullable = SQL_NULLABLE;
    }
    else if (icol == 3) {
        /* arc_credit_limit - DOUBLE */
        *pfSqlType = SQL_DOUBLE;
        *pcbColDef = 15;
        *pibScale = 0;
        *pfNullable = SQL_NO_NULLS;
    }

    return SQL_SUCCESS;
}

/* SQLBindCol */
SQLRETURN SQL_API SQLBindCol(
    SQLHSTMT hstmt,
    SQLUSMALLINT icol,
    SQLSMALLINT fCType,
    SQLPOINTER rgbValue,
    SQLLEN cbValueMax,
    SQLLEN *pcbValue)
{
    debug_log("SQLBindCol: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    if (icol >= 1 && icol <= 3) {
        stmt->bind_buffers[icol] = rgbValue;
        stmt->bind_indicators[icol] = pcbValue;
    }

    return SQL_SUCCESS;
}

/* SQLFetch - Return next row from hardcoded data */
SQLRETURN SQL_API SQLFetch(SQLHSTMT hstmt)
{
    debug_log("SQLFetch: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Move to next row */
    stmt->current_row++;

    if (stmt->current_row >= NUM_ROWS) {
        debug_log("SQLFetch: SQL_NO_DATA");
        return SQL_NO_DATA;
    }

    /* Copy data to bound buffers */
    RowData *row = &test_data[stmt->current_row];

    /* Column 1: customer (CHAR(8)) */
    if (stmt->bind_buffers[1]) {
        memcpy(stmt->bind_buffers[1], row->customer, 8);
        if (stmt->bind_indicators[1]) {
            *stmt->bind_indicators[1] = 8;
        }
    }

    /* Column 2: sum_amount (DOUBLE) */
    if (stmt->bind_buffers[2]) {
        *(double*)stmt->bind_buffers[2] = row->sum_amount;
        if (stmt->bind_indicators[2]) {
            *stmt->bind_indicators[2] = sizeof(double);
        }
    }

    /* Column 3: credit_limit (DOUBLE) */
    if (stmt->bind_buffers[3]) {
        *(double*)stmt->bind_buffers[3] = row->credit_limit;
        if (stmt->bind_indicators[3]) {
            *stmt->bind_indicators[3] = sizeof(double);
        }
    }

    debug_log("SQLFetch: SQL_SUCCESS");
    return SQL_SUCCESS;
}

/* SQLExtendedFetch - ODBC 2.x fetch function */
SQLRETURN SQL_API SQLExtendedFetch(
    SQLHSTMT hstmt,
    SQLUSMALLINT fFetchType,
    SQLLEN irow,
    SQLULEN *pcrow,
    SQLUSMALLINT *rgfRowStatus)
{
    char buf[256];
    sprintf(buf, "SQLExtendedFetch: called with FetchType=%d, irow=%ld", fFetchType, (long)irow);
    debug_log(buf);

    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) {
        debug_log("SQLExtendedFetch: bad magic!");
        return SQL_INVALID_HANDLE;
    }

    /* Only support SQL_FETCH_NEXT for now */
    if (fFetchType != SQL_FETCH_NEXT) {
        debug_log("SQLExtendedFetch: unsupported fetch type");
        return SQL_ERROR;
    }

    /* Load CSV data if needed */
    load_data_from_csv();

    /* Move to next row */
    stmt->current_row++;

    if (stmt->current_row >= num_data_rows) {
        debug_log("SQLExtendedFetch: SQL_NO_DATA");
        if (pcrow) *pcrow = 0;
        return SQL_NO_DATA;
    }

    RowData *row = &data_rows[stmt->current_row];
    sprintf(buf, "SQLExtendedFetch: Fetching row %d: customer='%s', sum=%.2f, credit=%.2f",
            stmt->current_row, row->customer, row->sum_amount, row->credit_limit);
    debug_log(buf);

    /* Calculate base address for row-wise binding with offset pointer */
    SQLULEN base_offset = 0;
    if (stmt->row_bind_offset_ptr) {
        base_offset = *stmt->row_bind_offset_ptr;
        sprintf(buf, "SQLExtendedFetch: Using bind offset %lu from ptr %p",
                (unsigned long)base_offset, stmt->row_bind_offset_ptr);
        debug_log(buf);
    }

    /* Copy data to bound columns */
    /* Column 1: customer (CHAR(8)) */
    if (stmt->bind_buffers[1]) {
        char *target = (char*)((char*)base_offset + (size_t)stmt->bind_buffers[1]);
        strncpy(target, row->customer, 8);
        target[8] = '\0';
        sprintf(buf, "SQLExtendedFetch: Wrote customer '%s' to %p", row->customer, target);
        debug_log(buf);
        if (stmt->bind_indicators[1]) {
            SQLLEN *ind_target = (SQLLEN*)((char*)base_offset + (size_t)stmt->bind_indicators[1]);
            *ind_target = 8;
        }
    }

    /* Column 2: sum_amount (DOUBLE) */
    if (stmt->bind_buffers[2]) {
        double *target = (double*)((char*)base_offset + (size_t)stmt->bind_buffers[2]);
        *target = row->sum_amount;
        sprintf(buf, "SQLExtendedFetch: Wrote sum_amount %.2f to %p", row->sum_amount, target);
        debug_log(buf);
        if (stmt->bind_indicators[2]) {
            SQLLEN *ind_target = (SQLLEN*)((char*)base_offset + (size_t)stmt->bind_indicators[2]);
            *ind_target = sizeof(double);
        }
    }

    /* Column 3: credit_limit (DOUBLE) */
    if (stmt->bind_buffers[3]) {
        double *target = (double*)((char*)base_offset + (size_t)stmt->bind_buffers[3]);
        *target = row->credit_limit;
        sprintf(buf, "SQLExtendedFetch: Wrote credit_limit %.2f to %p", row->credit_limit, target);
        debug_log(buf);
        if (stmt->bind_indicators[3]) {
            SQLLEN *ind_target = (SQLLEN*)((char*)base_offset + (size_t)stmt->bind_indicators[3]);
            *ind_target = sizeof(double);
        }
    }

    /* Set row count and status */
    if (pcrow) *pcrow = 1;
    if (rgfRowStatus) rgfRowStatus[0] = SQL_ROW_SUCCESS;

    debug_log("SQLExtendedFetch: SQL_SUCCESS");
    return SQL_SUCCESS;
}

/* SQLFreeStmt */
SQLRETURN SQL_API SQLFreeStmt(
    SQLHSTMT hstmt,
    SQLUSMALLINT fOption)
{
    char buf[128];
    sprintf(buf, "SQLFreeStmt: called with option=%d", fOption);
    debug_log(buf);

    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) {
        debug_log("SQLFreeStmt: bad magic!");
        return SQL_ERROR;
    }

    if (fOption == SQL_CLOSE) {
        debug_log("SQLFreeStmt: SQL_CLOSE - resetting cursor");
        stmt->current_row = -1;
    }
    else if (fOption == SQL_UNBIND) {
        debug_log("SQLFreeStmt: SQL_UNBIND - clearing bindings");
        memset(stmt->bind_buffers, 0, sizeof(stmt->bind_buffers));
        memset(stmt->bind_indicators, 0, sizeof(stmt->bind_indicators));
    }
    else if (fOption == SQL_DROP) {
        debug_log("SQLFreeStmt: SQL_DROP - freeing statement");
        free(stmt);
    }
    else {
        sprintf(buf, "SQLFreeStmt: unknown option %d", fOption);
        debug_log(buf);
    }

    return SQL_SUCCESS;
}

/* SQLGetDiagRecW */
SQLRETURN SQL_API SQLGetDiagRecW(
    SQLSMALLINT HandleType,
    SQLHANDLE Handle,
    SQLSMALLINT RecNumber,
    SQLWCHAR *Sqlstate,
    SQLINTEGER *NativeError,
    SQLWCHAR *MessageText,
    SQLSMALLINT BufferLength,
    SQLSMALLINT *TextLength)
{
    debug_log("SQLGetDiagRecW: called");
    if (RecNumber != 1) return SQL_NO_DATA;

    /* Return success state */
    wcscpy(Sqlstate, L"00000");
    *NativeError = 0;
    wcscpy(MessageText, L"Success");
    *TextLength = 7;

    return SQL_SUCCESS;
}

/* Stub implementations for other required functions */
SQLRETURN SQL_API SQLSetEnvAttr(SQLHENV h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER l) {
    debug_log("SQLSetEnvAttr: called");
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLGetEnvAttr(SQLHENV h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER bl, SQLINTEGER *sl) {
    debug_log("SQLGetEnvAttr: called");
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLSetConnectAttr(SQLHDBC h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER l) {
    debug_log("SQLSetConnectAttr: called");
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLSetConnectAttrW(SQLHDBC h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER l) {
    debug_log("SQLSetConnectAttrW: called");
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLGetConnectAttr(SQLHDBC h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER bl, SQLINTEGER *sl) {
    debug_log("SQLGetConnectAttr: called");
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLGetConnectAttrW(SQLHDBC h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER bl, SQLINTEGER *sl) {
    debug_log("SQLGetConnectAttrW: called");
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLSetStmtAttr(SQLHSTMT h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER l) {
    char buf[128];
    sprintf(buf, "SQLSetStmtAttr: called with attr=%d, value=%p, len=%d", a, v, l);
    debug_log(buf);

    Statement *stmt = (Statement*)h;
    if (stmt && stmt->magic == STMT_MAGIC) {
        /* SQL_ATTR_ROW_BIND_OFFSET_PTR = 23 */
        if (a == 23) {
            stmt->row_bind_offset_ptr = (SQLULEN*)v;
            sprintf(buf, "SQLSetStmtAttr: set row_bind_offset_ptr to %p", v);
            debug_log(buf);
        }
        /* SQL_ATTR_ROW_BIND_TYPE = 5 */
        else if (a == 5) {
            stmt->row_bind_type = (SQLULEN)v;
            sprintf(buf, "SQLSetStmtAttr: set row_bind_type to %lu", (unsigned long)v);
            debug_log(buf);
        }
    }

    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLSetStmtAttrW(SQLHSTMT h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER l) {
    debug_log("SQLSetStmtAttrW: called");
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLGetStmtAttr(SQLHSTMT h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER bl, SQLINTEGER *sl) {
    char buf[128];
    sprintf(buf, "SQLGetStmtAttr: called with attr=%d, v=%p, bl=%d", a, v, bl);
    debug_log(buf);

    /* For descriptor handle requests (10010-10013), return a dummy handle */
    if (a >= 10010 && a <= 10013) {
        if (v) {
            /* Return a non-null dummy handle (just use statement handle itself) */
            *(SQLHANDLE*)v = h;
        }
        if (sl) *sl = sizeof(SQLHANDLE);
        debug_log("SQLGetStmtAttr: returning dummy descriptor handle");
        return SQL_SUCCESS;
    }

    /* For other attributes, return 0 */
    if (v && bl >= sizeof(SQLINTEGER)) {
        *(SQLINTEGER*)v = 0;
    }
    if (sl) *sl = sizeof(SQLINTEGER);
    debug_log("SQLGetStmtAttr: returning SQL_SUCCESS");
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLGetStmtAttrW(SQLHSTMT h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER bl, SQLINTEGER *sl) {
    char buf[128];
    sprintf(buf, "SQLGetStmtAttrW: called with attr=%d, v=%p, bl=%d", a, v, bl);
    debug_log(buf);

    /* For descriptor handle requests (10010-10013), return a dummy handle */
    if (a >= 10010 && a <= 10013) {
        if (v) {
            /* Return a non-null dummy handle (just use statement handle itself) */
            *(SQLHANDLE*)v = h;
        }
        if (sl) *sl = sizeof(SQLHANDLE);
        debug_log("SQLGetStmtAttrW: returning dummy descriptor handle");
        return SQL_SUCCESS;
    }

    /* For other attributes, return 0 */
    if (v && bl >= sizeof(SQLINTEGER)) {
        *(SQLINTEGER*)v = 0;
    }
    if (sl) *sl = sizeof(SQLINTEGER);
    debug_log("SQLGetStmtAttrW: returning SQL_SUCCESS");
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLGetFunctions(SQLHDBC h, SQLUSMALLINT fid, SQLUSMALLINT *supported) {
    debug_log("SQLGetFunctions: called");
    /* Say we support everything */
    if (fid == SQL_API_ODBC3_ALL_FUNCTIONS) {
        memset(supported, 0xFF, sizeof(SQLUSMALLINT) * SQL_API_ODBC3_ALL_FUNCTIONS_SIZE);
    } else {
        *supported = SQL_TRUE;
    }
    return SQL_SUCCESS;
}
/* SQLColAttribute - ANSI version (ODBC 3.x) */
SQLRETURN SQL_API SQLColAttribute(
    SQLHSTMT hstmt,
    SQLUSMALLINT icol,
    SQLUSMALLINT iField,
    SQLPOINTER pCharAttr,
    SQLSMALLINT cbCharAttrMax,
    SQLSMALLINT *pcbCharAttr,
    SQLLEN *pNumAttr)
{
    char buf[128];
    sprintf(buf, "SQLColAttribute: called (ANSI) col=%d field=%d", icol, iField);
    debug_log(buf);

    /* Handle common field requests */
    switch(iField) {
        case SQL_DESC_NAME:
        case SQL_DESC_LABEL:
            if (pCharAttr && cbCharAttrMax > 0) {
                if (icol == 1) strncpy((char*)pCharAttr, "arc_customer", cbCharAttrMax);
                else if (icol == 2) strncpy((char*)pCharAttr, "sum_amount", cbCharAttrMax);
                else if (icol == 3) strncpy((char*)pCharAttr, "arc_credit_limit", cbCharAttrMax);
                ((char*)pCharAttr)[cbCharAttrMax-1] = '\0';
                if (pcbCharAttr) *pcbCharAttr = strlen((char*)pCharAttr);
            }
            break;
        case SQL_DESC_TYPE:
        case SQL_DESC_CONCISE_TYPE:
            if (pNumAttr) {
                if (icol == 1) *pNumAttr = SQL_CHAR;
                else *pNumAttr = SQL_DOUBLE;
            }
            break;
        case SQL_DESC_LENGTH:
        case SQL_DESC_OCTET_LENGTH:
            if (pNumAttr) {
                if (icol == 1) *pNumAttr = 8;
                else *pNumAttr = 8; /* sizeof(double) */
            }
            break;
        case SQL_DESC_NULLABLE:
            if (pNumAttr) {
                if (icol == 1 || icol == 3) *pNumAttr = SQL_NO_NULLS;
                else *pNumAttr = SQL_NULLABLE;
            }
            break;
        case 16: /* SQL_DESC_PRECISION */
            if (pNumAttr) {
                if (icol == 1) *pNumAttr = 8; /* CHAR(8) precision */
                else *pNumAttr = 15; /* DOUBLE precision */
            }
            break;
        case 17: /* SQL_DESC_SCALE */
            if (pNumAttr) {
                if (icol == 1) *pNumAttr = 0; /* CHAR has no scale */
                else *pNumAttr = 2; /* DOUBLE scale 2 decimal places */
            }
            break;
        case 11: /* SQL_DESC_SEARCHABLE */
            if (pNumAttr) *pNumAttr = 3; /* SQL_PRED_BASIC - searchable */
            break;
        case 22: /* SQL_DESC_UNSIGNED */
            if (pNumAttr) {
                if (icol == 1) *pNumAttr = 1; /* CHAR is "unsigned" */
                else *pNumAttr = 0; /* DOUBLE can be signed */
            }
            break;
        case 23: /* SQL_DESC_UPDATABLE */
            if (pNumAttr) *pNumAttr = 0; /* SQL_ATTR_READONLY */
            break;
        case 1212: /* SQL_DESC_AUTO_UNIQUE_VALUE */
            if (pNumAttr) *pNumAttr = 0; /* SQL_FALSE - not auto-increment */
            break;
        case 10: /* SQL_DESC_DISPLAY_SIZE */
            if (pNumAttr) {
                if (icol == 1) *pNumAttr = 8; /* CHAR(8) needs 8 chars to display */
                else *pNumAttr = 24; /* DOUBLE needs ~24 chars to display */
            }
            break;
        default:
            sprintf(buf, "SQLColAttribute: unhandled field=%d, returning 0", iField);
            debug_log(buf);
            if (pNumAttr) *pNumAttr = 0;
            if (pcbCharAttr) *pcbCharAttr = 0;
            break;
    }

    return SQL_SUCCESS;
}

/* SQLColAttributeW - Unicode version (ODBC 3.x) */
SQLRETURN SQL_API SQLColAttributeW(
    SQLHSTMT hstmt,
    SQLUSMALLINT icol,
    SQLUSMALLINT iField,
    SQLPOINTER pCharAttr,
    SQLSMALLINT cbCharAttrMax,
    SQLSMALLINT *pcbCharAttr,
    SQLLEN *pNumAttr)
{
    char buf[128];
    sprintf(buf, "SQLColAttributeW: called col=%d field=%d", icol, iField);
    debug_log(buf);

    /* Handle common field requests */
    switch(iField) {
        case SQL_DESC_NAME:
        case SQL_DESC_LABEL:
            if (pCharAttr && cbCharAttrMax > 0) {
                if (icol == 1) wcsncpy((SQLWCHAR*)pCharAttr, L"arc_customer", cbCharAttrMax/sizeof(SQLWCHAR));
                else if (icol == 2) wcsncpy((SQLWCHAR*)pCharAttr, L"sum_amount", cbCharAttrMax/sizeof(SQLWCHAR));
                else if (icol == 3) wcsncpy((SQLWCHAR*)pCharAttr, L"arc_credit_limit", cbCharAttrMax/sizeof(SQLWCHAR));
                ((SQLWCHAR*)pCharAttr)[(cbCharAttrMax/sizeof(SQLWCHAR))-1] = L'\0';
                if (pcbCharAttr) *pcbCharAttr = wcslen((SQLWCHAR*)pCharAttr) * sizeof(SQLWCHAR);
            }
            break;
        case SQL_DESC_TYPE:
        case SQL_DESC_CONCISE_TYPE:
            if (pNumAttr) {
                if (icol == 1) *pNumAttr = SQL_CHAR;
                else *pNumAttr = SQL_DOUBLE;
            }
            break;
        case SQL_DESC_LENGTH:
        case SQL_DESC_OCTET_LENGTH:
            if (pNumAttr) {
                if (icol == 1) *pNumAttr = 8;
                else *pNumAttr = 8; /* sizeof(double) */
            }
            break;
        case SQL_DESC_NULLABLE:
            if (pNumAttr) {
                if (icol == 1 || icol == 3) *pNumAttr = SQL_NO_NULLS;
                else *pNumAttr = SQL_NULLABLE;
            }
            break;
        case 16: /* SQL_DESC_PRECISION */
            if (pNumAttr) {
                if (icol == 1) *pNumAttr = 8; /* CHAR(8) precision */
                else *pNumAttr = 15; /* DOUBLE precision */
            }
            break;
        case 17: /* SQL_DESC_SCALE */
            if (pNumAttr) {
                if (icol == 1) *pNumAttr = 0; /* CHAR has no scale */
                else *pNumAttr = 2; /* DOUBLE scale 2 decimal places */
            }
            break;
        case 11: /* SQL_DESC_SEARCHABLE */
            if (pNumAttr) *pNumAttr = 3; /* SQL_PRED_BASIC - searchable */
            break;
        case 22: /* SQL_DESC_UNSIGNED */
            if (pNumAttr) {
                if (icol == 1) *pNumAttr = 1; /* CHAR is "unsigned" */
                else *pNumAttr = 0; /* DOUBLE can be signed */
            }
            break;
        case 23: /* SQL_DESC_UPDATABLE */
            if (pNumAttr) *pNumAttr = 0; /* SQL_ATTR_READONLY */
            break;
        case 1212: /* SQL_DESC_AUTO_UNIQUE_VALUE */
            if (pNumAttr) *pNumAttr = 0; /* SQL_FALSE - not auto-increment */
            break;
        case 10: /* SQL_DESC_DISPLAY_SIZE */
            if (pNumAttr) {
                if (icol == 1) *pNumAttr = 8; /* CHAR(8) needs 8 chars to display */
                else *pNumAttr = 24; /* DOUBLE needs ~24 chars to display */
            }
            break;
        default:
            sprintf(buf, "SQLColAttribute: unhandled field=%d, returning 0", iField);
            debug_log(buf);
            if (pNumAttr) *pNumAttr = 0;
            if (pcbCharAttr) *pcbCharAttr = 0;
            break;
    }

    return SQL_SUCCESS;
}

/* SQLColAttributesW - ODBC 2.x deprecated version */
SQLRETURN SQL_API SQLColAttributesW(SQLHSTMT h, SQLUSMALLINT c, SQLUSMALLINT f, SQLPOINTER p, SQLSMALLINT cb, SQLSMALLINT *pcb, SQLLEN *pl) {
    debug_log("SQLColAttributesW: called");
    /* Return dummy values */
    if (f == SQL_DESC_LABEL && p && cb > 0) {
        if (c == 1) wcscpy((SQLWCHAR*)p, L"arc_customer");
        else if (c == 2) wcscpy((SQLWCHAR*)p, L"sum");
        else if (c == 3) wcscpy((SQLWCHAR*)p, L"arc_credit_limit");
        if (pcb) *pcb = wcslen((SQLWCHAR*)p) * sizeof(SQLWCHAR);
    }
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLGetDiagFieldW(SQLSMALLINT ht, SQLHANDLE h, SQLSMALLINT rn, SQLSMALLINT di, SQLPOINTER dp, SQLSMALLINT bl, SQLSMALLINT *sl) {
    debug_log("SQLGetDiagFieldW: called");
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLGetInfo(SQLHDBC h, SQLUSMALLINT t, SQLPOINTER v, SQLSMALLINT bl, SQLSMALLINT *sl) {
    char buf[128];
    sprintf(buf, "SQLGetInfo: called with type=%d", t);
    debug_log(buf);

    /* Return appropriate values for common info types */
    switch(t) {
        case SQL_DRIVER_ODBC_VER:
            strcpy((char*)v, "03.00");
            if (sl) *sl = 5;
            break;
        case SQL_ODBC_VER:
            strcpy((char*)v, "03.00.0000");
            if (sl) *sl = 10;
            break;
        default:
            if (v && bl > 0) memset(v, 0, bl);
            if (sl) *sl = 0;
            break;
    }
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLGetInfoW(SQLHDBC h, SQLUSMALLINT t, SQLPOINTER v, SQLSMALLINT bl, SQLSMALLINT *sl) {
    char buf[128];
    sprintf(buf, "SQLGetInfoW: called with type=%d", t);
    debug_log(buf);

    /* Return appropriate values for common info types */
    switch(t) {
        case SQL_DRIVER_ODBC_VER:
            wcscpy((SQLWCHAR*)v, L"03.00");
            if (sl) *sl = 5 * sizeof(SQLWCHAR);
            break;
        case SQL_ODBC_VER:
            wcscpy((SQLWCHAR*)v, L"03.00.0000");
            if (sl) *sl = 10 * sizeof(SQLWCHAR);
            break;
        default:
            if (v && bl > 0) memset(v, 0, bl);
            if (sl) *sl = 0;
            break;
    }
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLRowCount(SQLHSTMT h, SQLLEN *rc) {
    debug_log("SQLRowCount: called");
    Statement *stmt = (Statement*)h;
    if (stmt && stmt->magic == STMT_MAGIC) {
        /* Return the number of rows in our hardcoded dataset */
        *rc = NUM_ROWS;
        char buf[64];
        sprintf(buf, "SQLRowCount: returning %d rows", NUM_ROWS);
        debug_log(buf);
    } else {
        *rc = -1;
        debug_log("SQLRowCount: invalid handle, returning -1");
    }
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLDisconnect(SQLHDBC h) {
    debug_log("SQLDisconnect: called");
    return SQL_SUCCESS;
}
SQLRETURN SQL_API SQLFreeHandle(SQLSMALLINT ht, SQLHANDLE h) {
    char buf[64];
    sprintf(buf, "SQLFreeHandle: type=%d", ht);
    debug_log(buf);
    if (ht == SQL_HANDLE_DBC || ht == SQL_HANDLE_STMT) {
        free(h);
    }
    return SQL_SUCCESS;
}

/* SQLTables - ANSI version - Return no tables */
SQLRETURN SQL_API SQLTables(
    SQLHSTMT hstmt,
    SQLCHAR *szCatalogName, SQLSMALLINT cchCatalogName,
    SQLCHAR *szSchemaName, SQLSMALLINT cchSchemaName,
    SQLCHAR *szTableName, SQLSMALLINT cchTableName,
    SQLCHAR *szTableType, SQLSMALLINT cchTableType)
{
    debug_log("SQLTables: called (ANSI)");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Set current_row beyond the end so SQLFetch returns SQL_NO_DATA */
    stmt->current_row = NUM_ROWS;
    return SQL_SUCCESS;
}

/* SQLTablesW - Unicode version - Return no tables */
SQLRETURN SQL_API SQLTablesW(
    SQLHSTMT hstmt,
    SQLWCHAR *szCatalogName, SQLSMALLINT cchCatalogName,
    SQLWCHAR *szSchemaName, SQLSMALLINT cchSchemaName,
    SQLWCHAR *szTableName, SQLSMALLINT cchTableName,
    SQLWCHAR *szTableType, SQLSMALLINT cchTableType)
{
    debug_log("SQLTablesW: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Set current_row beyond the end so SQLFetch returns SQL_NO_DATA */
    stmt->current_row = NUM_ROWS;
    return SQL_SUCCESS;
}

/* SQLColumns - ANSI version - Return no columns */
SQLRETURN SQL_API SQLColumns(
    SQLHSTMT hstmt,
    SQLCHAR *szCatalogName, SQLSMALLINT cchCatalogName,
    SQLCHAR *szSchemaName, SQLSMALLINT cchSchemaName,
    SQLCHAR *szTableName, SQLSMALLINT cchTableName,
    SQLCHAR *szColumnName, SQLSMALLINT cchColumnName)
{
    debug_log("SQLColumns: called (ANSI)");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Set current_row beyond the end so SQLFetch returns SQL_NO_DATA */
    stmt->current_row = NUM_ROWS;
    return SQL_SUCCESS;
}

/* SQLColumnsW - Unicode version - Return no columns */
SQLRETURN SQL_API SQLColumnsW(
    SQLHSTMT hstmt,
    SQLWCHAR *szCatalogName, SQLSMALLINT cchCatalogName,
    SQLWCHAR *szSchemaName, SQLSMALLINT cchSchemaName,
    SQLWCHAR *szTableName, SQLSMALLINT cchTableName,
    SQLWCHAR *szColumnName, SQLSMALLINT cchColumnName)
{
    debug_log("SQLColumnsW: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Set current_row beyond the end so SQLFetch returns SQL_NO_DATA */
    stmt->current_row = NUM_ROWS;
    return SQL_SUCCESS;
}

/* SQLGetTypeInfo - ANSI version - Return minimal type info */
SQLRETURN SQL_API SQLGetTypeInfo(SQLHSTMT hstmt, SQLSMALLINT fSqlType)
{
    debug_log("SQLGetTypeInfo: called (ANSI)");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Set current_row beyond the end so SQLFetch returns SQL_NO_DATA */
    stmt->current_row = NUM_ROWS;
    return SQL_SUCCESS;
}

/* SQLGetTypeInfoW - Unicode version - Return minimal type info */
SQLRETURN SQL_API SQLGetTypeInfoW(SQLHSTMT hstmt, SQLSMALLINT fSqlType)
{
    debug_log("SQLGetTypeInfoW: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Set current_row beyond the end so SQLFetch returns SQL_NO_DATA */
    stmt->current_row = NUM_ROWS;
    return SQL_SUCCESS;
}
