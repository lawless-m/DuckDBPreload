/* ODBC function stubs for simple_odbc driver */

#include <windows.h>
#include <sql.h>
#include <sqlext.h>
#include <stdio.h>

/* Debug logging */
static void stub_log(const char *msg) {
    FILE *f = fopen("C:\\tmp\\simple_odbc_debug.log", "a");
    if (f) {
        fprintf(f, "%s\n", msg);
        fclose(f);
    }
}

/* Stub implementations - all return SQL_SUCCESS or SQL_ERROR as appropriate */

SQLRETURN SQL_API SQLBindParameter(SQLHSTMT h, SQLUSMALLINT p, SQLSMALLINT io, SQLSMALLINT vt, SQLSMALLINT pt, SQLULEN cs, SQLSMALLINT dd, SQLPOINTER pv, SQLLEN bl, SQLLEN *si) {
    stub_log("SQLBindParameter: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLBrowseConnect(SQLHDBC h, SQLCHAR *incs, SQLSMALLINT l1, SQLCHAR *outcs, SQLSMALLINT l2, SQLSMALLINT *l3) {
    stub_log("SQLBrowseConnect: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLBrowseConnectW(SQLHDBC h, SQLWCHAR *incs, SQLSMALLINT l1, SQLWCHAR *outcs, SQLSMALLINT l2, SQLSMALLINT *l3) {
    stub_log("SQLBrowseConnectW: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLBulkOperations(SQLHSTMT h, SQLUSMALLINT op) {
    stub_log("SQLBulkOperations: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLCancel(SQLHSTMT h) {
    stub_log("SQLCancel: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLCloseCursor(SQLHSTMT h) {
    stub_log("SQLCloseCursor: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLColumnPrivileges(SQLHSTMT h, SQLCHAR *c1, SQLSMALLINT l1, SQLCHAR *c2, SQLSMALLINT l2, SQLCHAR *c3, SQLSMALLINT l3, SQLCHAR *c4, SQLSMALLINT l4) {
    stub_log("SQLColumnPrivileges: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLColumnPrivilegesW(SQLHSTMT h, SQLWCHAR *c1, SQLSMALLINT l1, SQLWCHAR *c2, SQLSMALLINT l2, SQLWCHAR *c3, SQLSMALLINT l3, SQLWCHAR *c4, SQLSMALLINT l4) {
    stub_log("SQLColumnPrivilegesW: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLCopyDesc(SQLHDESC s, SQLHDESC t) {
    stub_log("SQLCopyDesc: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLDescribeParam(SQLHSTMT h, SQLUSMALLINT p, SQLSMALLINT *dt, SQLULEN *ps, SQLSMALLINT *dd, SQLSMALLINT *n) {
    stub_log("SQLDescribeParam: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLEndTran(SQLSMALLINT ht, SQLHANDLE h, SQLSMALLINT ct) {
    stub_log("SQLEndTran: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLError(SQLHENV e, SQLHDBC d, SQLHSTMT s, SQLCHAR *ss, SQLINTEGER *ne, SQLCHAR *msg, SQLSMALLINT bl, SQLSMALLINT *tl) {
    stub_log("SQLError: called (stub)");
    return SQL_NO_DATA;
}

SQLRETURN SQL_API SQLErrorW(SQLHENV e, SQLHDBC d, SQLHSTMT s, SQLWCHAR *ss, SQLINTEGER *ne, SQLWCHAR *msg, SQLSMALLINT bl, SQLSMALLINT *tl) {
    stub_log("SQLErrorW: called (stub)");
    return SQL_NO_DATA;
}

SQLRETURN SQL_API SQLExecute(SQLHSTMT h) {
    stub_log("SQLExecute: called (stub)");
    return SQL_ERROR;
}

/* SQLExtendedFetch is implemented in simple_odbc.c */

SQLRETURN SQL_API SQLFetchScroll(SQLHSTMT h, SQLSMALLINT fo, SQLLEN fr) {
    stub_log("SQLFetchScroll: called (stub)");
    return SQL_NO_DATA;
}

SQLRETURN SQL_API SQLForeignKeys(SQLHSTMT h, SQLCHAR *pkc, SQLSMALLINT l1, SQLCHAR *pks, SQLSMALLINT l2, SQLCHAR *pkt, SQLSMALLINT l3, SQLCHAR *fkc, SQLSMALLINT l4, SQLCHAR *fks, SQLSMALLINT l5, SQLCHAR *fkt, SQLSMALLINT l6) {
    stub_log("SQLForeignKeys: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLForeignKeysW(SQLHSTMT h, SQLWCHAR *pkc, SQLSMALLINT l1, SQLWCHAR *pks, SQLSMALLINT l2, SQLWCHAR *pkt, SQLSMALLINT l3, SQLWCHAR *fkc, SQLSMALLINT l4, SQLWCHAR *fks, SQLSMALLINT l5, SQLWCHAR *fkt, SQLSMALLINT l6) {
    stub_log("SQLForeignKeysW: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLGetConnectOption(SQLHDBC h, SQLUSMALLINT opt, SQLPOINTER val) {
    stub_log("SQLGetConnectOption: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLGetConnectOptionW(SQLHDBC h, SQLUSMALLINT opt, SQLPOINTER val) {
    stub_log("SQLGetConnectOptionW: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLGetCursorName(SQLHSTMT h, SQLCHAR *cn, SQLSMALLINT bl, SQLSMALLINT *nl) {
    stub_log("SQLGetCursorName: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLGetCursorNameW(SQLHSTMT h, SQLWCHAR *cn, SQLSMALLINT bl, SQLSMALLINT *nl) {
    stub_log("SQLGetCursorNameW: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLGetData(SQLHSTMT h, SQLUSMALLINT c, SQLSMALLINT tt, SQLPOINTER tv, SQLLEN bl, SQLLEN *si) {
    stub_log("SQLGetData: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLGetDescField(SQLHDESC h, SQLSMALLINT r, SQLSMALLINT f, SQLPOINTER v, SQLINTEGER bl, SQLINTEGER *sl) {
    stub_log("SQLGetDescField: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLGetDescFieldW(SQLHDESC h, SQLSMALLINT r, SQLSMALLINT f, SQLPOINTER v, SQLINTEGER bl, SQLINTEGER *sl) {
    stub_log("SQLGetDescFieldW: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLGetDescRec(SQLHDESC h, SQLSMALLINT r, SQLCHAR *n, SQLSMALLINT bl, SQLSMALLINT *sl, SQLSMALLINT *t, SQLSMALLINT *st, SQLLEN *l, SQLSMALLINT *p, SQLSMALLINT *s, SQLSMALLINT *nu) {
    stub_log("SQLGetDescRec: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLGetDescRecW(SQLHDESC h, SQLSMALLINT r, SQLWCHAR *n, SQLSMALLINT bl, SQLSMALLINT *sl, SQLSMALLINT *t, SQLSMALLINT *st, SQLLEN *l, SQLSMALLINT *p, SQLSMALLINT *s, SQLSMALLINT *nu) {
    stub_log("SQLGetDescRecW: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLGetDiagField(SQLSMALLINT ht, SQLHANDLE h, SQLSMALLINT rn, SQLSMALLINT di, SQLPOINTER dp, SQLSMALLINT bl, SQLSMALLINT *sl) {
    stub_log("SQLGetDiagField: called (stub)");
    return SQL_NO_DATA;
}

SQLRETURN SQL_API SQLGetDiagRec(SQLSMALLINT ht, SQLHANDLE h, SQLSMALLINT rn, SQLCHAR *ss, SQLINTEGER *ne, SQLCHAR *mt, SQLSMALLINT bl, SQLSMALLINT *tl) {
    stub_log("SQLGetDiagRec: called (stub)");
    return SQL_NO_DATA;
}

SQLRETURN SQL_API SQLGetStmtOption(SQLHSTMT h, SQLUSMALLINT opt, SQLPOINTER val) {
    stub_log("SQLGetStmtOption: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLMoreResults(SQLHSTMT h) {
    stub_log("SQLMoreResults: called (stub)");
    return SQL_NO_DATA;
}

SQLRETURN SQL_API SQLNativeSql(SQLHDBC h, SQLCHAR *insql, SQLINTEGER l1, SQLCHAR *outsql, SQLINTEGER l2, SQLINTEGER *l3) {
    stub_log("SQLNativeSql: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLNativeSqlW(SQLHDBC h, SQLWCHAR *insql, SQLINTEGER l1, SQLWCHAR *outsql, SQLINTEGER l2, SQLINTEGER *l3) {
    stub_log("SQLNativeSqlW: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLNumParams(SQLHSTMT h, SQLSMALLINT *pc) {
    stub_log("SQLNumParams: called (stub)");
    if (pc) *pc = 0;
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLParamData(SQLHSTMT h, SQLPOINTER *v) {
    stub_log("SQLParamData: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLParamOptions(SQLHSTMT h, SQLULEN cr, SQLULEN *rp) {
    stub_log("SQLParamOptions: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLPrepare(SQLHSTMT h, SQLCHAR *sql, SQLINTEGER tl) {
    stub_log("SQLPrepare: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLPrepareW(SQLHSTMT h, SQLWCHAR *sql, SQLINTEGER tl) {
    stub_log("SQLPrepareW: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLPrimaryKeys(SQLHSTMT h, SQLCHAR *c, SQLSMALLINT l1, SQLCHAR *s, SQLSMALLINT l2, SQLCHAR *t, SQLSMALLINT l3) {
    stub_log("SQLPrimaryKeys: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLPrimaryKeysW(SQLHSTMT h, SQLWCHAR *c, SQLSMALLINT l1, SQLWCHAR *s, SQLSMALLINT l2, SQLWCHAR *t, SQLSMALLINT l3) {
    stub_log("SQLPrimaryKeysW: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLProcedureColumns(SQLHSTMT h, SQLCHAR *c1, SQLSMALLINT l1, SQLCHAR *c2, SQLSMALLINT l2, SQLCHAR *c3, SQLSMALLINT l3, SQLCHAR *c4, SQLSMALLINT l4) {
    stub_log("SQLProcedureColumns: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLProcedureColumnsW(SQLHSTMT h, SQLWCHAR *c1, SQLSMALLINT l1, SQLWCHAR *c2, SQLSMALLINT l2, SQLWCHAR *c3, SQLSMALLINT l3, SQLWCHAR *c4, SQLSMALLINT l4) {
    stub_log("SQLProcedureColumnsW: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLProcedures(SQLHSTMT h, SQLCHAR *c1, SQLSMALLINT l1, SQLCHAR *c2, SQLSMALLINT l2, SQLCHAR *c3, SQLSMALLINT l3) {
    stub_log("SQLProcedures: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLProceduresW(SQLHSTMT h, SQLWCHAR *c1, SQLSMALLINT l1, SQLWCHAR *c2, SQLSMALLINT l2, SQLWCHAR *c3, SQLSMALLINT l3) {
    stub_log("SQLProceduresW: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLPutData(SQLHSTMT h, SQLPOINTER d, SQLLEN sl) {
    stub_log("SQLPutData: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLSetConnectOption(SQLHDBC h, SQLUSMALLINT opt, SQLULEN val) {
    stub_log("SQLSetConnectOption: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLSetConnectOptionW(SQLHDBC h, SQLUSMALLINT opt, SQLULEN val) {
    stub_log("SQLSetConnectOptionW: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLSetCursorName(SQLHSTMT h, SQLCHAR *cn, SQLSMALLINT nl) {
    stub_log("SQLSetCursorName: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLSetCursorNameW(SQLHSTMT h, SQLWCHAR *cn, SQLSMALLINT nl) {
    stub_log("SQLSetCursorNameW: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLSetDescField(SQLHDESC h, SQLSMALLINT r, SQLSMALLINT f, SQLPOINTER v, SQLINTEGER bl) {
    stub_log("SQLSetDescField: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLSetDescFieldW(SQLHDESC h, SQLSMALLINT r, SQLSMALLINT f, SQLPOINTER v, SQLINTEGER bl) {
    stub_log("SQLSetDescFieldW: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLSetDescRec(SQLHDESC h, SQLSMALLINT r, SQLSMALLINT t, SQLSMALLINT st, SQLLEN l, SQLSMALLINT p, SQLSMALLINT s, SQLPOINTER dp, SQLLEN *sl, SQLLEN *ip) {
    stub_log("SQLSetDescRec: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLSetParam(SQLHSTMT h, SQLUSMALLINT p, SQLSMALLINT vt, SQLSMALLINT pt, SQLULEN lp, SQLSMALLINT ps, SQLPOINTER pv, SQLLEN *si) {
    stub_log("SQLSetParam: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLSetPos(SQLHSTMT h, SQLSETPOSIROW r, SQLUSMALLINT op, SQLUSMALLINT lt) {
    stub_log("SQLSetPos: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLSetScrollOptions(SQLHSTMT h, SQLUSMALLINT c, SQLLEN kr, SQLUSMALLINT rs) {
    stub_log("SQLSetScrollOptions: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLSetStmtOption(SQLHSTMT h, SQLUSMALLINT opt, SQLULEN val) {
    stub_log("SQLSetStmtOption: called (stub)");
    return SQL_SUCCESS;
}

SQLRETURN SQL_API SQLSpecialColumns(SQLHSTMT h, SQLUSMALLINT it, SQLCHAR *c, SQLSMALLINT l1, SQLCHAR *s, SQLSMALLINT l2, SQLCHAR *t, SQLSMALLINT l3, SQLUSMALLINT sc, SQLUSMALLINT nu) {
    stub_log("SQLSpecialColumns: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLSpecialColumnsW(SQLHSTMT h, SQLUSMALLINT it, SQLWCHAR *c, SQLSMALLINT l1, SQLWCHAR *s, SQLSMALLINT l2, SQLWCHAR *t, SQLSMALLINT l3, SQLUSMALLINT sc, SQLUSMALLINT nu) {
    stub_log("SQLSpecialColumnsW: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLStatistics(SQLHSTMT h, SQLCHAR *c, SQLSMALLINT l1, SQLCHAR *s, SQLSMALLINT l2, SQLCHAR *t, SQLSMALLINT l3, SQLUSMALLINT u, SQLUSMALLINT r) {
    stub_log("SQLStatistics: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLStatisticsW(SQLHSTMT h, SQLWCHAR *c, SQLSMALLINT l1, SQLWCHAR *s, SQLSMALLINT l2, SQLWCHAR *t, SQLSMALLINT l3, SQLUSMALLINT u, SQLUSMALLINT r) {
    stub_log("SQLStatisticsW: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLTablePrivileges(SQLHSTMT h, SQLCHAR *c, SQLSMALLINT l1, SQLCHAR *s, SQLSMALLINT l2, SQLCHAR *t, SQLSMALLINT l3) {
    stub_log("SQLTablePrivileges: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLTablePrivilegesW(SQLHSTMT h, SQLWCHAR *c, SQLSMALLINT l1, SQLWCHAR *s, SQLSMALLINT l2, SQLWCHAR *t, SQLSMALLINT l3) {
    stub_log("SQLTablePrivilegesW: called (stub)");
    return SQL_ERROR;
}

SQLRETURN SQL_API SQLTransact(SQLHENV e, SQLHDBC d, SQLUSMALLINT ct) {
    stub_log("SQLTransact: called (stub)");
    return SQL_SUCCESS;
}
