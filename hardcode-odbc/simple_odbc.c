/* Simple ODBC driver with hardcoded data */

#include <windows.h>
#include <sql.h>
#include <sqlext.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

/* Hardcoded data - 16 rows */
static RowData test_data[] = {
    {"400024  ", 4938.46, 15000.0},
    {"425002  ", 4400.00, 350000.0},
    {"457523  ", 12135.98, 0.0},
    {"994392  ", 10800.00, 45000.0},
    {"425073  ", 513383.16, 300000.0},
    {"425162  ", 12064.73, 120000.0},
    {"457531  ", 0.0, 40000.0},
    {"993715  ", 8424.38, 0.0},
    {"992280  ", 100.00, 10000.0},
    {"994205  ", 2083.34, 30000.0},
    {"BPC-0011", 2280.00, 0.0},
    {"BPC-0016", 1100.00, 0.0},
    {"BPC-0017", 1200.00, 0.0},
    {"REBV    ", 100.00, 0.0},
    {"TEST001 ", 5000.00, 25000.0},
    {"TEST002 ", 10000.00, 50000.0}
};

#define NUM_ROWS (sizeof(test_data) / sizeof(test_data[0]))

/* Connection and statement structures */
typedef struct {
    SQLINTEGER magic;
} Connection;

typedef struct {
    SQLINTEGER magic;
    int current_row;
    char *bound_col1;
    double *bound_col2;
    double *bound_col3;
    SQLLEN *ind1, *ind2, *ind3;
} Statement;

#define CONN_MAGIC 0x434F4E4E
#define STMT_MAGIC 0x53544D54

/* DLL entry point */
BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        char buf[256];
        debug_log("========== DLL_PROCESS_ATTACH ==========");
        GetModuleFileNameA(hinstDLL, buf, sizeof(buf));
        debug_log(buf);
    }
    return TRUE;
}

/* SQLAllocHandle */
SQLRETURN SQL_API SQLAllocHandle(SQLSMALLINT ht, SQLHANDLE ih, SQLHANDLE *oh) {
    if (ht == SQL_HANDLE_ENV) {
        debug_log("SQLAllocHandle: ENV");
        *oh = (SQLHANDLE)1;
        return SQL_SUCCESS;
    }
    if (ht == SQL_HANDLE_DBC) {
        debug_log("SQLAllocHandle: DBC");
        Connection *conn = (Connection*)malloc(sizeof(Connection));
        conn->magic = CONN_MAGIC;
        *oh = (SQLHANDLE)conn;
        char buf[128];
        sprintf(buf, "SQLAllocHandle: DBC created at %p, magic=%08X", conn, conn->magic);
        debug_log(buf);
        return SQL_SUCCESS;
    }
    if (ht == SQL_HANDLE_STMT) {
        Connection *conn = (Connection*)ih;
        char buf[128];
        sprintf(buf, "SQLAllocHandle: STMT, conn=%p", conn);
        debug_log(buf);

        if (!conn) {
            debug_log("SQLAllocHandle: STMT, conn is NULL!");
            return SQL_ERROR;
        }

        sprintf(buf, "SQLAllocHandle: STMT, conn->magic=%08X (expected %08X)",
                conn->magic, CONN_MAGIC);
        debug_log(buf);

        if (conn->magic != CONN_MAGIC) {
            debug_log("SQLAllocHandle: STMT, magic mismatch!");
            return SQL_ERROR;
        }

        Statement *stmt = (Statement*)malloc(sizeof(Statement));
        stmt->magic = STMT_MAGIC;
        stmt->current_row = -1;
        stmt->bound_col1 = NULL;
        stmt->bound_col2 = NULL;
        stmt->bound_col3 = NULL;
        stmt->ind1 = stmt->ind2 = stmt->ind3 = NULL;
        *oh = (SQLHANDLE)stmt;
        debug_log("SQLAllocHandle: STMT created successfully");
        return SQL_SUCCESS;
    }
    return SQL_ERROR;
}

/* ODBC 2.x compatibility functions */
SQLRETURN SQL_API SQLAllocEnv(SQLHENV *phenv) {
    debug_log("SQLAllocEnv: called (ODBC 2.x compat)");
    return SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, phenv);
}

SQLRETURN SQL_API SQLAllocConnect(SQLHENV henv, SQLHDBC *phdbc) {
    debug_log("SQLAllocConnect: called (ODBC 2.x compat)");
    return SQLAllocHandle(SQL_HANDLE_DBC, henv, phdbc);
}

SQLRETURN SQL_API SQLAllocStmt(SQLHDBC hdbc, SQLHSTMT *phstmt) {
    debug_log("SQLAllocStmt: called (ODBC 2.x compat)");
    return SQLAllocHandle(SQL_HANDLE_STMT, hdbc, phstmt);
}

/* SQLSetEnvAttr */
SQLRETURN SQL_API SQLSetEnvAttr(SQLHENV h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER l) {
    debug_log("SQLSetEnvAttr: called");
    return SQL_SUCCESS;
}

/* SQLGetInfo */
SQLRETURN SQL_API SQLGetInfo(SQLHDBC h, SQLUSMALLINT t, SQLPOINTER v, SQLSMALLINT bl, SQLSMALLINT *sl) {
    char buf[64];
    sprintf(buf, "SQLGetInfo: called with type=%d", t);
    debug_log(buf);

    /* Handle specific info types that need real values */
    switch(t) {
        case 6:   /* SQL_DATA_SOURCE_NAME */
        case 17:  /* SQL_DBMS_NAME */
            if (v && bl > 0) {
                strncpy((char*)v, "SimpleODBC", bl);
                ((char*)v)[bl-1] = '\0';
                if (sl) *sl = strlen((char*)v);
            }
            return SQL_SUCCESS;

        case 1:   /* SQL_ACCESSIBLE_PROCEDURES */
        case 8:   /* SQL_ACCESSIBLE_TABLES */
            if (v && bl >= 2) {
                strcpy((char*)v, "N");
                if (sl) *sl = 1;
            }
            return SQL_SUCCESS;

        case 79:  /* SQL_IDENTIFIER_QUOTE_CHAR */
            if (v && bl >= 2) {
                ((char*)v)[0] = '"';
                ((char*)v)[1] = '\0';
                if (sl) *sl = 1;
            }
            return SQL_SUCCESS;

        case 26:  /* SQL_DEFAULT_TXN_ISOLATION */
            if (v && bl >= sizeof(SQLUINTEGER)) {
                *(SQLUINTEGER*)v = 0;  /* No transactions supported */
                if (sl) *sl = sizeof(SQLUINTEGER);
            }
            return SQL_SUCCESS;

        default:
            /* Return empty/default values for all other info types */
            if (v && bl > 0) {
                memset(v, 0, bl);
            }
            if (sl) *sl = 0;
            return SQL_SUCCESS;
    }
}

/* SQLGetFunctions */
SQLRETURN SQL_API SQLGetFunctions(SQLHDBC h, SQLUSMALLINT fid, SQLUSMALLINT *sup) {
    char buf[128];
    sprintf(buf, "SQLGetFunctions: called with fid=%d", fid);
    debug_log(buf);

    if (!sup) return SQL_ERROR;

    /* SQL_API_ALL_FUNCTIONS = 0 - return array of all supported functions */
    if (fid == 0) {
        /* Return SQL_TRUE for all functions (100 function slots) */
        memset(sup, SQL_TRUE, 100 * sizeof(SQLUSMALLINT));
        debug_log("SQLGetFunctions: returning all functions supported");
        return SQL_SUCCESS;
    }

    /* SQL_API_ODBC3_ALL_FUNCTIONS = 999 - return bitmap of all ODBC 3 functions */
    if (fid == 999) {
        /* Return bitmap for ODBC 3.x functions (SQL_API_ODBC3_ALL_FUNCTIONS_SIZE = 250 words) */
        memset(sup, 0, 250 * sizeof(SQLUSMALLINT));
        /* Set bits for functions we support */
        /* Bit array format: bit N indicates SQL_API_* function N is supported */
        /* For simplicity, we'll just say we support common functions */
        debug_log("SQLGetFunctions: returning ODBC3 function bitmap");
        return SQL_SUCCESS;
    }

    /* Check specific function IDs */
    /* Common function IDs from sql.h */
    switch(fid) {
        case 40:  /* SQL_API_SQLTABLES */
        case 41:  /* SQL_API_SQLCOLUMNS */
        case 47:  /* SQL_API_SQLGETTYPEINFO */
        case 1:   /* SQL_API_SQLALLOCHANDLE */
        case 2:   /* SQL_API_SQLBINDCOL */
        case 7:   /* SQL_API_SQLCONNECT */
        case 8:   /* SQL_API_SQLDRIVERCONNECT */
        case 9:   /* SQL_API_SQLDISCONNECT */
        case 11:  /* SQL_API_SQLEXECDIRECT */
        case 13:  /* SQL_API_SQLFETCH */
        case 15:  /* SQL_API_SQLFREEHANDLE */
        case 16:  /* SQL_API_SQLFREESTMT */
        case 17:  /* SQL_API_SQLGETCONNECTATTR */
        case 23:  /* SQL_API_SQLGETINFO */
        case 27:  /* SQL_API_SQLNUMRESULTCOLS */
        case 33:  /* SQL_API_SQLROWCOUNT */
        case 36:  /* SQL_API_SQLSETCONNECTATTR */
        case 38:  /* SQL_API_SQLSETSTMTATTR */
        case 45:  /* SQL_API_SQLDESCRIBECOL */
        case 1003: /* SQL_API_SQLCOLATTRIBUTE */
            *sup = SQL_TRUE;
            sprintf(buf, "SQLGetFunctions: function %d is supported", fid);
            debug_log(buf);
            break;
        default:
            *sup = SQL_FALSE;
            sprintf(buf, "SQLGetFunctions: function %d is NOT supported", fid);
            debug_log(buf);
            break;
    }

    return SQL_SUCCESS;
}

/* SQLSetConnectAttr */
SQLRETURN SQL_API SQLSetConnectAttr(SQLHDBC h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER l) {
    debug_log("SQLSetConnectAttr: called");
    return SQL_SUCCESS;
}

/* SQLGetConnectAttr */
SQLRETURN SQL_API SQLGetConnectAttr(SQLHDBC h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER bl, SQLINTEGER *sl) {
    debug_log("SQLGetConnectAttr: called");
    if (v && bl > 0) memset(v, 0, bl);
    if (sl) *sl = 0;
    return SQL_SUCCESS;
}

/* SQLGetConnectOption - ODBC 2.x */
SQLRETURN SQL_API SQLGetConnectOption(SQLHDBC hdbc, SQLUSMALLINT opt, SQLPOINTER val) {
    debug_log("SQLGetConnectOption: called (ODBC 2.x compat)");
    return SQLGetConnectAttr(hdbc, opt, val, SQL_MAX_OPTION_STRING_LENGTH, NULL);
}

/* SQLGetConnectOptionW - ODBC 2.x */
SQLRETURN SQL_API SQLGetConnectOptionW(SQLHDBC hdbc, SQLUSMALLINT opt, SQLPOINTER val) {
    debug_log("SQLGetConnectOptionW: called (ODBC 2.x compat)");
    return SQLGetConnectAttr(hdbc, opt, val, SQL_MAX_OPTION_STRING_LENGTH, NULL);
}

/* SQLSetConnectOption - ODBC 2.x */
SQLRETURN SQL_API SQLSetConnectOption(SQLHDBC hdbc, SQLUSMALLINT opt, SQLULEN val) {
    debug_log("SQLSetConnectOption: called (ODBC 2.x compat)");
    return SQLSetConnectAttr(hdbc, opt, (SQLPOINTER)val, 0);
}

/* SQLSetConnectOptionW - ODBC 2.x */
SQLRETURN SQL_API SQLSetConnectOptionW(SQLHDBC hdbc, SQLUSMALLINT opt, SQLULEN val) {
    debug_log("SQLSetConnectOptionW: called (ODBC 2.x compat)");
    return SQLSetConnectAttr(hdbc, opt, (SQLPOINTER)val, 0);
}

/* SQLConnect */
SQLRETURN SQL_API SQLConnect(
    SQLHDBC hdbc,
    SQLCHAR *szDSN, SQLSMALLINT cchDSN,
    SQLCHAR *szUID, SQLSMALLINT cchUID,
    SQLCHAR *szPWD, SQLSMALLINT cchPWD)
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

    /* Reset cursor to start */
    stmt->current_row = -1;
    debug_log("SQLExecDirect: returning SQL_SUCCESS");

    return SQL_SUCCESS;
}

/* SQLExecDirectW - Accept any SQL, return hardcoded data */
SQLRETURN SQL_API SQLExecDirectW(
    SQLHSTMT hstmt,
    SQLWCHAR *szSqlStr,
    SQLINTEGER cchSqlStr)
{
    debug_log("SQLExecDirectW: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Reset cursor */
    stmt->current_row = -1;
    debug_log("SQLExecDirectW: returning SQL_SUCCESS");
    return SQL_SUCCESS;
}

/* SQLPrepare - ANSI version */
SQLRETURN SQL_API SQLPrepare(
    SQLHSTMT hstmt,
    SQLCHAR *szSqlStr,
    SQLINTEGER cchSqlStr)
{
    debug_log("SQLPrepare: called (ANSI)");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Just reset cursor - we don't actually parse or prepare */
    stmt->current_row = -1;
    debug_log("SQLPrepare: returning SQL_SUCCESS");
    return SQL_SUCCESS;
}

/* SQLPrepareW - Unicode version */
SQLRETURN SQL_API SQLPrepareW(
    SQLHSTMT hstmt,
    SQLWCHAR *szSqlStr,
    SQLINTEGER cchSqlStr)
{
    debug_log("SQLPrepareW: called (Unicode)");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Just reset cursor - we don't actually parse or prepare */
    stmt->current_row = -1;
    debug_log("SQLPrepareW: returning SQL_SUCCESS");
    return SQL_SUCCESS;
}

/* SQLExecute - Execute a prepared statement */
SQLRETURN SQL_API SQLExecute(SQLHSTMT hstmt)
{
    debug_log("SQLExecute: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Reset cursor */
    stmt->current_row = -1;
    debug_log("SQLExecute: returning SQL_SUCCESS");
    return SQL_SUCCESS;
}

/* SQLNumResultCols */
SQLRETURN SQL_API SQLNumResultCols(SQLHSTMT h, SQLSMALLINT *cc) {
    debug_log("SQLNumResultCols: called");
    *cc = 3;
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
    char buf[128];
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
    } else if (icol == 2) {
        /* sum - DOUBLE */
        if (szColName && cchColNameMax > 0) {
            strncpy((char*)szColName, "sum", cchColNameMax);
            szColName[cchColNameMax-1] = '\0';
        }
        if (pcchColName) *pcchColName = 3;
        if (pfSqlType) *pfSqlType = SQL_DOUBLE;
        if (pcbColDef) *pcbColDef = 15;
        if (pibScale) *pibScale = 2;
        if (pfNullable) *pfNullable = SQL_NULLABLE;
    } else if (icol == 3) {
        /* arc_credit_limit - DOUBLE */
        if (szColName && cchColNameMax > 0) {
            strncpy((char*)szColName, "arc_credit_limit", cchColNameMax);
            szColName[cchColNameMax-1] = '\0';
        }
        if (pcchColName) *pcchColName = 16;
        if (pfSqlType) *pfSqlType = SQL_DOUBLE;
        if (pcbColDef) *pcbColDef = 15;
        if (pibScale) *pibScale = 2;
        if (pfNullable) *pfNullable = SQL_NO_NULLS;
    }

    debug_log("SQLDescribeCol: returning SQL_SUCCESS");
    return SQL_SUCCESS;
}

/* SQLDescribeColW - Unicode version */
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
    char buf[128];
    sprintf(buf, "SQLDescribeColW: called for column %d", icol);
    debug_log(buf);

    if (icol == 1) {
        if (szColName && cchColNameMax > 0) {
            wcsncpy(szColName, L"arc_customer", cchColNameMax);
            szColName[cchColNameMax-1] = L'\0';
        }
        if (pcchColName) *pcchColName = 12;
        if (pfSqlType) *pfSqlType = SQL_CHAR;
        if (pcbColDef) *pcbColDef = 8;
        if (pibScale) *pibScale = 0;
        if (pfNullable) *pfNullable = SQL_NO_NULLS;
    } else if (icol == 2) {
        if (szColName && cchColNameMax > 0) {
            wcsncpy(szColName, L"sum", cchColNameMax);
            szColName[cchColNameMax-1] = L'\0';
        }
        if (pcchColName) *pcchColName = 3;
        if (pfSqlType) *pfSqlType = SQL_DOUBLE;
        if (pcbColDef) *pcbColDef = 15;
        if (pibScale) *pibScale = 2;
        if (pfNullable) *pfNullable = SQL_NULLABLE;
    } else if (icol == 3) {
        if (szColName && cchColNameMax > 0) {
            wcsncpy(szColName, L"arc_credit_limit", cchColNameMax);
            szColName[cchColNameMax-1] = L'\0';
        }
        if (pcchColName) *pcchColName = 16;
        if (pfSqlType) *pfSqlType = SQL_DOUBLE;
        if (pcbColDef) *pcbColDef = 15;
        if (pibScale) *pibScale = 2;
        if (pfNullable) *pfNullable = SQL_NO_NULLS;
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
                else if (icol == 2) strncpy((char*)pCharAttr, "sum", cbCharAttrMax);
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
                else if (icol == 2) wcsncpy((SQLWCHAR*)pCharAttr, L"sum", cbCharAttrMax/sizeof(SQLWCHAR));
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
            if (pNumAttr) *pNumAttr = 0;
            if (pcbCharAttr) *pcbCharAttr = 0;
            break;
    }

    return SQL_SUCCESS;
}

/* SQLBindCol */
SQLRETURN SQL_API SQLBindCol(
    SQLHSTMT h,
    SQLUSMALLINT icol,
    SQLSMALLINT tt,
    SQLPOINTER tv,
    SQLLEN bl,
    SQLLEN *ind)
{
    debug_log("SQLBindCol: called");
    Statement *stmt = (Statement*)h;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    if (icol == 1) {
        stmt->bound_col1 = (char*)tv;
        stmt->ind1 = ind;
    } else if (icol == 2) {
        stmt->bound_col2 = (double*)tv;
        stmt->ind2 = ind;
    } else if (icol == 3) {
        stmt->bound_col3 = (double*)tv;
        stmt->ind3 = ind;
    }

    return SQL_SUCCESS;
}

/* SQLFetch */
SQLRETURN SQL_API SQLFetch(SQLHSTMT h) {
    debug_log("SQLFetch: called");
    Statement *stmt = (Statement*)h;
    if (stmt->magic != STMT_MAGIC) {
        debug_log("SQLFetch: bad magic!");
        return SQL_ERROR;
    }

    stmt->current_row++;

    if (stmt->current_row >= NUM_ROWS) {
        debug_log("SQLFetch: SQL_NO_DATA");
        return SQL_NO_DATA;
    }

    /* Copy data to bound buffers */
    if (stmt->bound_col1) {
        memcpy(stmt->bound_col1, test_data[stmt->current_row].customer, 8);
        stmt->bound_col1[8] = '\0';
        if (stmt->ind1) *stmt->ind1 = 8;
    }
    if (stmt->bound_col2) {
        *stmt->bound_col2 = test_data[stmt->current_row].sum_amount;
        if (stmt->ind2) *stmt->ind2 = sizeof(double);
    }
    if (stmt->bound_col3) {
        *stmt->bound_col3 = test_data[stmt->current_row].credit_limit;
        if (stmt->ind3) *stmt->ind3 = sizeof(double);
    }

    debug_log("SQLFetch: SQL_SUCCESS");
    return SQL_SUCCESS;
}

/* SQLExtendedFetch - ODBC 2.x compatibility */
SQLRETURN SQL_API SQLExtendedFetch(
    SQLHSTMT hstmt,
    SQLUSMALLINT fFetchType,
    SQLLEN irow,
    SQLULEN *pcrow,
    SQLUSMALLINT *rgfRowStatus)
{
    char buf[128];
    sprintf(buf, "SQLExtendedFetch: called with FetchType=%d", fFetchType);
    debug_log(buf);

    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) {
        debug_log("SQLExtendedFetch: bad magic!");
        return SQL_ERROR;
    }

    /* Only support SQL_FETCH_NEXT */
    if (fFetchType != 1) { /* SQL_FETCH_NEXT = 1 */
        debug_log("SQLExtendedFetch: unsupported fetch type");
        return SQL_ERROR;
    }

    stmt->current_row++;

    if (stmt->current_row >= NUM_ROWS) {
        debug_log("SQLExtendedFetch: SQL_NO_DATA");
        if (pcrow) *pcrow = 0;
        return SQL_NO_DATA;
    }

    sprintf(buf, "SQLExtendedFetch: Fetching row %d", stmt->current_row);
    debug_log(buf);

    /* Copy data to bound buffers */
    if (stmt->bound_col1) {
        memcpy(stmt->bound_col1, test_data[stmt->current_row].customer, 8);
        stmt->bound_col1[8] = '\0';
        if (stmt->ind1) *stmt->ind1 = 8;
    }
    if (stmt->bound_col2) {
        *stmt->bound_col2 = test_data[stmt->current_row].sum_amount;
        if (stmt->ind2) *stmt->ind2 = sizeof(double);
    }
    if (stmt->bound_col3) {
        *stmt->bound_col3 = test_data[stmt->current_row].credit_limit;
        if (stmt->ind3) *stmt->ind3 = sizeof(double);
    }

    if (pcrow) *pcrow = 1; /* 1 row fetched */
    if (rgfRowStatus) rgfRowStatus[0] = 0; /* SQL_ROW_SUCCESS */

    debug_log("SQLExtendedFetch: SQL_SUCCESS");
    return SQL_SUCCESS;
}

/* SQLSetStmtAttr */
SQLRETURN SQL_API SQLSetStmtAttr(SQLHSTMT h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER l) {
    debug_log("SQLSetStmtAttr: called");
    return SQL_SUCCESS;
}

/* SQLGetStmtAttr */
SQLRETURN SQL_API SQLGetStmtAttr(SQLHSTMT h, SQLINTEGER a, SQLPOINTER v, SQLINTEGER bl, SQLINTEGER *sl) {
    char buf[128];
    sprintf(buf, "SQLGetStmtAttr: called with attr=%d, v=%p, bl=%d", a, v, bl);
    debug_log(buf);

    /* SQL_ATTR_APP_ROW_DESC, etc - return dummy descriptor handles */
    if (a == 10010 || a == 10011 || a == 10012 || a == 10013) {
        if (v) *(SQLHANDLE*)v = (SQLHANDLE)1;
        if (sl) *sl = sizeof(SQLHANDLE);
        debug_log("SQLGetStmtAttr: returning dummy descriptor handle");
        return SQL_SUCCESS;
    }

    /* Default: return 0 */
    if (v && bl > 0) memset(v, 0, bl);
    if (sl) *sl = 0;
    debug_log("SQLGetStmtAttr: returning SQL_SUCCESS");
    return SQL_SUCCESS;
}

/* SQLGetStmtOption - ODBC 2.x */
SQLRETURN SQL_API SQLGetStmtOption(SQLHSTMT hstmt, SQLUSMALLINT opt, SQLPOINTER val) {
    debug_log("SQLGetStmtOption: called (ODBC 2.x compat)");
    return SQLGetStmtAttr(hstmt, opt, val, SQL_MAX_OPTION_STRING_LENGTH, NULL);
}

/* SQLSetStmtOption - ODBC 2.x */
SQLRETURN SQL_API SQLSetStmtOption(SQLHSTMT hstmt, SQLUSMALLINT opt, SQLULEN val) {
    debug_log("SQLSetStmtOption: called (ODBC 2.x compat)");
    return SQLSetStmtAttr(hstmt, opt, (SQLPOINTER)val, 0);
}

/* SQLFreeStmt */
SQLRETURN SQL_API SQLFreeStmt(SQLHSTMT h, SQLUSMALLINT opt) {
    char buf[64];
    sprintf(buf, "SQLFreeStmt: called with option=%d", opt);
    debug_log(buf);

    Statement *stmt = (Statement*)h;
    if (stmt && stmt->magic == STMT_MAGIC) {
        if (opt == SQL_CLOSE || opt == 0) {
            /* SQL_CLOSE - reset cursor */
            stmt->current_row = -1;
            debug_log("SQLFreeStmt: SQL_CLOSE - resetting cursor");
        } else if (opt == SQL_UNBIND || opt == 2) {
            /* SQL_UNBIND - clear column bindings */
            stmt->bound_col1 = NULL;
            stmt->bound_col2 = NULL;
            stmt->bound_col3 = NULL;
            stmt->ind1 = stmt->ind2 = stmt->ind3 = NULL;
            debug_log("SQLFreeStmt: SQL_UNBIND - clearing bindings");
        } else if (opt == 1) {
            /* SQL_DROP - free the statement handle */
            debug_log("SQLFreeStmt: SQL_DROP - freeing statement");
            stmt->magic = 0;
            free(stmt);
            return SQL_SUCCESS;
        } else if (opt == 3) {
            /* SQL_RESET_PARAMS - reset parameter bindings (we don't support params) */
            debug_log("SQLFreeStmt: SQL_RESET_PARAMS - no-op");
        } else {
            sprintf(buf, "SQLFreeStmt: unknown option %d", opt);
            debug_log(buf);
        }
    }

    return SQL_SUCCESS;
}

/* SQLRowCount */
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

/* SQLDisconnect */
SQLRETURN SQL_API SQLDisconnect(SQLHDBC h) {
    debug_log("SQLDisconnect: called");
    return SQL_SUCCESS;
}

/* SQLFreeHandle */
SQLRETURN SQL_API SQLFreeHandle(SQLSMALLINT ht, SQLHANDLE h) {
    char buf[64];
    sprintf(buf, "SQLFreeHandle: type=%d", ht);
    debug_log(buf);
    if (ht == SQL_HANDLE_DBC || ht == SQL_HANDLE_STMT) {
        free(h);
    }
    return SQL_SUCCESS;
}

/* SQLGetDiagRec - stub */
SQLRETURN SQL_API SQLGetDiagRec(
    SQLSMALLINT ht,
    SQLHANDLE h,
    SQLSMALLINT rn,
    SQLCHAR *ss,
    SQLINTEGER *ne,
    SQLCHAR *mt,
    SQLSMALLINT bl,
    SQLSMALLINT *tl)
{
    debug_log("SQLGetDiagRec: called");
    return SQL_NO_DATA;
}

/* SQLError - ODBC 2.x compatibility */
SQLRETURN SQL_API SQLError(
    SQLHENV henv,
    SQLHDBC hdbc,
    SQLHSTMT hstmt,
    SQLCHAR *szSqlState,
    SQLINTEGER *pfNativeError,
    SQLCHAR *szErrorMsg,
    SQLSMALLINT cbErrorMsgMax,
    SQLSMALLINT *pcbErrorMsg)
{
    debug_log("SQLError: called (ODBC 2.x compat)");
    return SQL_NO_DATA;
}

/* SQLErrorW - ODBC 2.x compatibility */
SQLRETURN SQL_API SQLErrorW(
    SQLHENV henv,
    SQLHDBC hdbc,
    SQLHSTMT hstmt,
    SQLWCHAR *szSqlState,
    SQLINTEGER *pfNativeError,
    SQLWCHAR *szErrorMsg,
    SQLSMALLINT cbErrorMsgMax,
    SQLSMALLINT *pcbErrorMsg)
{
    debug_log("SQLErrorW: called (ODBC 2.x compat)");
    return SQL_NO_DATA;
}

/* SQLGetDiagRecW - stub */
SQLRETURN SQL_API SQLGetDiagRecW(
    SQLSMALLINT ht,
    SQLHANDLE h,
    SQLSMALLINT rn,
    SQLWCHAR *ss,
    SQLINTEGER *ne,
    SQLWCHAR *mt,
    SQLSMALLINT bl,
    SQLSMALLINT *tl)
{
    debug_log("SQLGetDiagRecW: called");
    return SQL_NO_DATA;
}

/* SQLGetDiagField - stub */
SQLRETURN SQL_API SQLGetDiagField(
    SQLSMALLINT ht,
    SQLHANDLE h,
    SQLSMALLINT rn,
    SQLSMALLINT di,
    SQLPOINTER dp,
    SQLSMALLINT bl,
    SQLSMALLINT *sl)
{
    debug_log("SQLGetDiagField: called");
    if (dp && bl > 0) memset(dp, 0, bl);
    if (sl) *sl = 0;
    return SQL_NO_DATA;
}

/* SQLGetDiagFieldW - stub */
SQLRETURN SQL_API SQLGetDiagFieldW(
    SQLSMALLINT ht,
    SQLHANDLE h,
    SQLSMALLINT rn,
    SQLSMALLINT di,
    SQLPOINTER dp,
    SQLSMALLINT bl,
    SQLSMALLINT *sl)
{
    debug_log("SQLGetDiagFieldW: called");
    if (dp && bl > 0) memset(dp, 0, bl);
    if (sl) *sl = 0;
    return SQL_NO_DATA;
}

/* SQLGetTypeInfo - stub */
SQLRETURN SQL_API SQLGetTypeInfo(SQLHSTMT hstmt, SQLSMALLINT fSqlType)
{
    debug_log("SQLGetTypeInfo: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Set current_row beyond the end so SQLFetch returns SQL_NO_DATA */
    stmt->current_row = NUM_ROWS;
    return SQL_SUCCESS;
}

/* SQLGetTypeInfoW - stub */
SQLRETURN SQL_API SQLGetTypeInfoW(SQLHSTMT hstmt, SQLSMALLINT fSqlType)
{
    debug_log("SQLGetTypeInfoW: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Set current_row beyond the end so SQLFetch returns SQL_NO_DATA */
    stmt->current_row = NUM_ROWS;
    return SQL_SUCCESS;
}

/* SQLTables - stub */
SQLRETURN SQL_API SQLTables(
    SQLHSTMT hstmt,
    SQLCHAR *szCatalogName,
    SQLSMALLINT cbCatalogName,
    SQLCHAR *szSchemaName,
    SQLSMALLINT cbSchemaName,
    SQLCHAR *szTableName,
    SQLSMALLINT cbTableName,
    SQLCHAR *szTableType,
    SQLSMALLINT cbTableType)
{
    debug_log("SQLTables: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Return no tables - set current_row beyond end so SQLFetch returns SQL_NO_DATA */
    stmt->current_row = NUM_ROWS;
    return SQL_SUCCESS;
}

/* SQLTablesW - stub */
SQLRETURN SQL_API SQLTablesW(
    SQLHSTMT hstmt,
    SQLWCHAR *szCatalogName,
    SQLSMALLINT cbCatalogName,
    SQLWCHAR *szSchemaName,
    SQLSMALLINT cbSchemaName,
    SQLWCHAR *szTableName,
    SQLSMALLINT cbTableName,
    SQLWCHAR *szTableType,
    SQLSMALLINT cbTableType)
{
    debug_log("SQLTablesW: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Return no tables */
    stmt->current_row = NUM_ROWS;
    return SQL_SUCCESS;
}

/* SQLColumns - stub */
SQLRETURN SQL_API SQLColumns(
    SQLHSTMT hstmt,
    SQLCHAR *szCatalogName,
    SQLSMALLINT cbCatalogName,
    SQLCHAR *szSchemaName,
    SQLSMALLINT cbSchemaName,
    SQLCHAR *szTableName,
    SQLSMALLINT cbTableName,
    SQLCHAR *szColumnName,
    SQLSMALLINT cbColumnName)
{
    debug_log("SQLColumns: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Return no columns - set current_row beyond end so SQLFetch returns SQL_NO_DATA */
    stmt->current_row = NUM_ROWS;
    return SQL_SUCCESS;
}

/* SQLColumnsW - stub */
SQLRETURN SQL_API SQLColumnsW(
    SQLHSTMT hstmt,
    SQLWCHAR *szCatalogName,
    SQLSMALLINT cbCatalogName,
    SQLWCHAR *szSchemaName,
    SQLSMALLINT cbSchemaName,
    SQLWCHAR *szTableName,
    SQLSMALLINT cbTableName,
    SQLWCHAR *szColumnName,
    SQLSMALLINT cbColumnName)
{
    debug_log("SQLColumnsW: called");
    Statement *stmt = (Statement*)hstmt;
    if (stmt->magic != STMT_MAGIC) return SQL_ERROR;

    /* Return no columns */
    stmt->current_row = NUM_ROWS;
    return SQL_SUCCESS;
}
