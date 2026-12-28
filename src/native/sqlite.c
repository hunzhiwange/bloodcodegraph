#include "../../target/sqlite/sqlite3.c"
#include <stdint.h>
#include <string.h>

#define DB(h) ((sqlite3 *)(uintptr_t)(h))
#define ST(h) ((sqlite3_stmt *)(uintptr_t)(h))

int bcg_sql_open(const char *path, int ro, uint64_t *out) {
    sqlite3 *db = NULL;
    int rc = sqlite3_open_v2(path, &db, ro ? SQLITE_OPEN_READONLY :
                             SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
    *out = (uintptr_t)db;
    return rc;
}

int bcg_sql_close(uint64_t h) { return sqlite3_close_v2(DB(h)); }
int bcg_sql_extended_error(uint64_t h) { return sqlite3_extended_errcode(DB(h)); }
int bcg_sql_auto(uint64_t h) { return sqlite3_get_autocommit(DB(h)); }
int bcg_sql_exec(uint64_t h, const char *sql) {
    return sqlite3_exec(DB(h), sql, NULL, NULL, NULL);
}

uint64_t bcg_sql_error(uint64_t h, uint8_t *dst, uint64_t cap) {
    const char *msg = sqlite3_errmsg(DB(h));
    size_t n = strlen(msg);
    if (n && n <= cap) memcpy(dst, msg, n);
    return n;
}

int bcg_sql_prepare(uint64_t h, const char *sql, uint64_t *out) {
    sqlite3_stmt *s = NULL;
    int rc = sqlite3_prepare_v2(DB(h), sql, -1, &s, NULL);
    *out = (uintptr_t)s;
    return rc;
}

int bcg_sql_finalize(uint64_t s) { return sqlite3_finalize(ST(s)); }
int bcg_sql_step(uint64_t s) { return sqlite3_step(ST(s)); }
int bcg_sql_reset(uint64_t s) {
    // step already reported the previous execution's result.
    sqlite3_reset(ST(s));
    return sqlite3_clear_bindings(ST(s));
}

int bcg_sql_null(uint64_t s, int i) { return sqlite3_bind_null(ST(s), i); }
int bcg_sql_int(uint64_t s, int i, int64_t x) { return sqlite3_bind_int64(ST(s), i, x); }
int bcg_sql_real(uint64_t s, int i, double x) { return sqlite3_bind_double(ST(s), i, x); }
int bcg_sql_bytes(uint64_t s, int i, int text, const uint8_t *p, uint64_t n) {
    if (!n) p = (const uint8_t *)"";
    return text ? sqlite3_bind_text64(ST(s), i, (const char *)p, n, SQLITE_TRANSIENT, SQLITE_UTF8)
                : sqlite3_bind_blob64(ST(s), i, p, n, SQLITE_TRANSIENT);
}

int bcg_sql_type(uint64_t s, int i) {
    if (i < 0 || i >= sqlite3_data_count(ST(s))) return 0;
    return sqlite3_column_type(ST(s), i);
}
int64_t bcg_sql_i64(uint64_t s, int i) { return sqlite3_column_int64(ST(s), i); }
double bcg_sql_f64(uint64_t s, int i) { return sqlite3_column_double(ST(s), i); }
int bcg_sql_copy(uint64_t s, int i, uint8_t *dst, uint64_t cap) {
    const void *p = sqlite3_column_type(ST(s), i) == SQLITE_TEXT ?
        (const void *)sqlite3_column_text(ST(s), i) : sqlite3_column_blob(ST(s), i);
    int n = sqlite3_column_bytes(ST(s), i);
    if (!p && sqlite3_errcode(sqlite3_db_handle(ST(s))) == SQLITE_NOMEM) return -1;
    if (n && (uint64_t)n <= cap) memcpy(dst, p, n);
    return n;
}
