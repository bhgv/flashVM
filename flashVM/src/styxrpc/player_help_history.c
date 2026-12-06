/* Copyright (c) 2026 bhgv
 * EN: Persist submitted documentation queries in the IDE host's local SQLite database.
 * RU: Сохранять отправленные запросы справки в локальной базе SQLite хоста IDE. */
#include "player_help_history.h"
#include <stdlib.h>
#include <string.h>

#if defined(FVM_HAS_SQLITE) && defined(FVM_STYXRPC_WINDOW)
#include <SDL.h>
#include <sqlite3.h>

#define HELP_HISTORY_LIMIT 50                    /* Maximum submitted queries kept per IDE profile. */
#define HELP_QUERY_BYTES 384                     /* Up to 96 UTF-16 units from the search field. */
#define HELP_HISTORY_FILE "help-search.sqlite3"  /* File inside the host's SDL application-state directory. */

static const char schema[] =                     /* Install the table and bounded retention in one transaction. */
    "BEGIN IMMEDIATE;"
    "CREATE TABLE IF NOT EXISTS help_search("
    "key TEXT PRIMARY KEY NOT NULL, query TEXT NOT NULL, rank INTEGER NOT NULL);"
    "CREATE TRIGGER IF NOT EXISTS help_search_prune AFTER INSERT ON help_search BEGIN "
    "DELETE FROM help_search WHERE key IN "
    "(SELECT key FROM help_search ORDER BY rank DESC LIMIT -1 OFFSET 50); END;"
    "COMMIT;";


/* EN: Open only the host-selected profile. Never receive a database path from a movie.
 * RU: Открыть только профиль, выбранный хостом. Путь базы не принимается от ролика. */
static sqlite3 *open_history(FVM_HelpHistory *store)
{
    const char *enabled = getenv("FVM_IDE_HISTORY");
    const char *path = getenv("FVM_IDE_HISTORY_FILE");
    char *prefix = NULL, *allocated = NULL;
    if (store->attempted)
    {
        return store->database;
    }
    if (!enabled || strcmp(enabled, "1"))
    {
        store->attempted = 1;
        return NULL;
    }
    if (!path || !*path)
    {
        prefix = SDL_GetPrefPath("FlashVM", "DesktopIDE");
        if (prefix)
        {
            size_t length = strlen(prefix);
            allocated = malloc(length + sizeof(HELP_HISTORY_FILE));
            if (allocated)
            {
                memcpy(allocated, prefix, length);
                memcpy(allocated + length, HELP_HISTORY_FILE, sizeof(HELP_HISTORY_FILE));
            }
            SDL_free(prefix);
        }
        path = allocated;
    }
    if (path && sqlite3_open_v2(path, &store->database, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL) == SQLITE_OK)
    {
        sqlite3_busy_timeout(store->database, 20);
        if (sqlite3_exec(store->database, schema, NULL, NULL, NULL) == SQLITE_OK)
        {
            store->attempted = 1;
            free(allocated);
            return store->database;
        }
    }
    free(allocated);
    fvm_help_history_close(store);
    return NULL;
}


/* EN: Admit a nonempty counted query that can be copied into a single suggestion row.
 * RU: Проверить непустой запрос заданной длины для одной строки подсказки. */
static int query_text(const FVM_Value *value)
{
    size_t size;
    if (value->type != FVM_VALUE_STRING)
    {
        return 0;
    }
    size = fvm_value_string_size(value);
    return size && size <= HELP_QUERY_BYTES && !memchr(value->string, 0, size) &&
        !memchr(value->string, '\n', size) && !memchr(value->string, '\r', size);
}


/* EN: Copy newest submitted queries into one bounded UTF-16 VM string.
 * RU: Скопировать последние отправленные запросы в ограниченную строку UTF-16 машины. */
static FVM_Result read_history(FVM_Context *context, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    unsigned short text[HELP_HISTORY_LIMIT * (HELP_QUERY_BYTES + 1U)];
    sqlite3_stmt *rows = NULL;
    size_t used = 0, remaining = HELP_HISTORY_LIMIT;
    sqlite3 *db;
    (void)receiver;
    (void)args;
    if (count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    db = open_history(state);
    if (db && sqlite3_prepare_v2(db, "SELECT query FROM help_search ORDER BY rank DESC", -1, &rows, NULL) == SQLITE_OK)
    {
        while (remaining && sqlite3_step(rows) == SQLITE_ROW)
        {
            const char *query = (const char *)sqlite3_column_text(rows, 0);
            int size = sqlite3_column_bytes(rows, 0);
            FVM_Value value;
            size_t units;
            if (size > 0 && size <= HELP_QUERY_BYTES && fvm_value_string_bytes(&value, query, (size_t)size) == FVM_OK &&
                query_text(&value) && fvm_value_get_utf16(&value, text + used, HELP_QUERY_BYTES, &units) == FVM_OK)
            {
                used += units;
                text[used++] = '\n';
                --remaining;
            }
        }
    }
    sqlite3_finalize(rows);
    return fvm_value_string_utf16(context, text, used, out);
}


/* EN: Upsert a query and its normalized spelling using bound values and an atomic recency update.
 * RU: Записать запрос и нормализованное написание связанными параметрами с атомарным обновлением давности. */
static FVM_Result record_history(FVM_Context *context, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    static const char insert[] = "INSERT INTO help_search(key, query, rank) VALUES(?1, ?2, "
        "(SELECT COALESCE(max(rank), 0) + 1 FROM help_search)) "
        "ON CONFLICT(key) DO UPDATE SET query=excluded.query, rank=excluded.rank";
    sqlite3_stmt *statement = NULL;
    sqlite3 *db;
    int saved = 0;
    (void)context;
    (void)receiver;
    if (count != 2 || !query_text(args) || !query_text(args + 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    db = open_history(state);
    if (db && sqlite3_prepare_v2(db, insert, -1, &statement, NULL) == SQLITE_OK &&
        sqlite3_bind_text(statement, 1, args[0].string, (int)fvm_value_string_size(args), SQLITE_TRANSIENT) == SQLITE_OK &&
        sqlite3_bind_text(statement, 2, args[1].string, (int)fvm_value_string_size(args + 1), SQLITE_TRANSIENT) == SQLITE_OK)
    {
        saved = sqlite3_step(statement) == SQLITE_DONE;
    }
    sqlite3_finalize(statement);
    fvm_value_boolean(out, saved);
    return FVM_OK;
}


/* EN/RU: See player_help_history.h. / См. player_help_history.h. */
FVM_Result fvm_help_history_install(FVM_Context *context, FVM_Object *input, FVM_HelpHistory *store)
{
    FVM_Value value;
    const char *enabled = getenv("FVM_IDE_HISTORY");
    const int active = enabled && !strcmp(enabled, "1");
    FVM_Result result;
    fvm_value_boolean(&value, active);
    result = fvm_object_set(context, input, "helpHistoryAvailable", &value);
    if (result == FVM_OK && active)
    {
        result = fvm_object_define_method_rooted(context, input, "helpHistory", read_history, store, NULL);
    }
    if (result == FVM_OK && active)
    {
        result = fvm_object_define_method_rooted(context, input, "recordHelpQuery", record_history, store, NULL);
    }
    return result;
}


/* EN/RU: See player_help_history.h. / См. player_help_history.h. */
void fvm_help_history_close(FVM_HelpHistory *store)
{
    if (store->database)
    {
        sqlite3_close(store->database);
    }
    store->database = NULL;
}
#else
/* EN/RU: Keep history optional in explicit non-SQLite profiles. / История необязательна без SQLite. */
FVM_Result fvm_help_history_install(FVM_Context *context, FVM_Object *input, FVM_HelpHistory *store)
{
    FVM_Value value;
    (void)store;
    fvm_value_boolean(&value, 0);
    return fvm_object_set(context, input, "helpHistoryAvailable", &value);
}


/* EN/RU: No database is allocated in this profile. / В этом профиле база не открывается. */
void fvm_help_history_close(FVM_HelpHistory *store)
{
    (void)store;
}
#endif
