/* Copyright (c) 2026 bhgv
 * EN: Identify, initialize and retain SQLite filesystem databases.
 * RU: Опознавать, создавать и удерживать базы файловой системы SQLite.
 */
#include "sqlite_volume.h"
#include <stdlib.h>
#include <string.h>

#define DVM_SQLITE_APPLICATION_ID 0x44564d46 /* SQLite application tag "DVMF". */
#define DVM_SQLITE_VERSION 1 /* Schema version maintained by this driver. */


/* EN: Execute a fixed SQL statement on the borrowed volume under its caller's lock.
 * RU: Выполнить постоянный SQL на заимствованном томе под замком вызывающего. */
int dvm_sqlite_exec(SqliteVolume *volume, const char *sql)
{
    return sqlite3_exec(volume->db, sql, NULL, NULL, NULL) == SQLITE_OK;
}


/* EN: Interrupt a long SQLite statement when its native caller cancels.
 * RU: Прервать долгий запрос SQLite при отмене нативным вызывающим. */
static int sqlite_progress(void *state)
{
    (void)state;
    return dvm_volume_cancelled();
}


/* EN: Wait at most two seconds for an external database writer, checking cancellation between retries.
 * RU: Ждать внешнего писателя не более двух секунд, проверяя отмену между попытками. */
static int sqlite_busy(void *state, int attempt)
{
    (void)state;
    if (attempt >= 100 || dvm_volume_cancelled())
    {
        return 0;
    }
    sqlite3_sleep(20);
    return !dvm_volume_cancelled();
}


/* EN: Finish the caller's transaction; failed commit rolls back before the lock is released.
 * RU: Завершить транзакцию вызывающего; при отказе commit откатить её до снятия замка. */
FVM_Result dvm_sqlite_end(SqliteVolume *volume, FVM_Result status)
{
    if (status == FVM_OK && !dvm_volume_cancelled() && dvm_sqlite_exec(volume, "COMMIT"))
    {
        return FVM_OK;
    }
    sqlite3_progress_handler(volume->db, 0, NULL, NULL);
    dvm_sqlite_exec(volume, "ROLLBACK");
    sqlite3_progress_handler(volume->db, 1000, sqlite_progress, NULL);
    return status == FVM_OK ? FVM_ERROR : status;
}


/* EN: Prepare an owned statement with row or parent ID bound to its first argument.
 * RU: Подготовить свой запрос с идентификатором строки или родителя в первом аргументе. */
sqlite3_stmt *dvm_sqlite_statement(SqliteVolume *volume, const char *sql, sqlite3_int64 id)
{
    sqlite3_stmt *query = NULL;
    if (sqlite3_prepare_v2(volume->db, sql, -1, &query, NULL) != SQLITE_OK ||
        sqlite3_bind_int64(query, 1, id) != SQLITE_OK)
    {
        sqlite3_finalize(query);
        return NULL;
    }
    return query;
}


/* EN: Advance the borrowed statement to one canonical file metadata row.
 * RU: Продвинуть заимствованный запрос до метаданных одного канонического узла. */
FVM_Result dvm_sqlite_row(sqlite3_stmt *query, SqliteNode *node)
{
    if (!query)
    {
        return FVM_ERROR;
    }
    int result = sqlite3_step(query);
    if (result != SQLITE_ROW)
    {
        return result == SQLITE_DONE ? FVM_NOT_FOUND : FVM_ERROR;
    }
    const char *name = (const char *)sqlite3_column_text(query, 1);
    int length = sqlite3_column_bytes(query, 1);
    char normalized[DVM_NS_PATH_LIMIT];
    sqlite3_int64 size = sqlite3_column_int64(query, 3);
    if (!name || length <= 0 || (size_t)length >= sizeof(node->name) || size < 0 ||
        strlen(name) != (size_t)length || strchr(name, '/') ||
        !dvm_volume_path(name, normalized) || strcmp(name, normalized))
    {
        return FVM_ERROR;
    }
    node->id = sqlite3_column_int64(query, 0);
    memcpy(node->name, name, (size_t)length + 1);
    node->directory = sqlite3_column_int(query, 2);
    node->size = (uint64_t)size;
    node->modified = (uint64_t)sqlite3_column_int64(query, 4);
    return FVM_OK;
}


/* EN: Look up a stable row identity on the borrowed and locked connection.
 * RU: Найти закреплённый идентификатор строки в заимствованном соединении под замком. */
FVM_Result dvm_sqlite_node(SqliteVolume *volume, sqlite3_int64 id, SqliteNode *node)
{
    sqlite3_stmt *query = dvm_sqlite_statement(volume,
        "SELECT " DVM_SQLITE_ROW " FROM dvm_files WHERE id=?1", id);
    FVM_Result status = dvm_sqlite_row(query, node);
    sqlite3_finalize(query);
    return status;
}


/* EN: Fill caller metadata for a borrowed row and mount policy.
 * RU: Заполнить метаданные вызывающего из заимствованной строки и режима монтирования. */
void dvm_sqlite_node_info(SqliteVolume *volume, const SqliteNode *node, FVM_FileInfo *info)
{
    unsigned mode = dvm_volume_mode(node->name, 0, node->directory, volume->writable);
    dvm_volume_info(info, node->name, (uint64_t)node->id, node->size, node->modified, mode, node->directory);
}


/* EN: Release one native root reference; close the connection after the last owner.
 * RU: Снять ссылку корня; после последнего владельца закрыть соединение. */
void dvm_sqlite_release(SqliteVolume *volume)
{
    fvm_port_sync_lock(volume->lock);
    int last = --volume->references == 0;
    fvm_port_sync_unlock(volume->lock);
    if (last)
    {
        sqlite3_close(volume->db);
        dvm_anchor_release(volume->parent);
        fvm_port_sync_destroy(volume->lock);
        free(volume);
    }
}


/* EN: Read a single integer PRAGMA or schema query before publishing the database.
 * RU: Прочитать целое значение PRAGMA или запроса схемы до публикации базы. */
static int scalar(SqliteVolume *volume, const char *sql, int *value)
{
    sqlite3_stmt *query = NULL;
    int ok = sqlite3_prepare_v2(volume->db, sql, -1, &query, NULL) == SQLITE_OK &&
        sqlite3_step(query) == SQLITE_ROW;
    if (ok)
    {
        *value = sqlite3_column_int(query, 0);
    }
    sqlite3_finalize(query);
    return ok;
}


/* EN: Initialize only an empty host-selected database, atomically with its application tag.
 * RU: Создать схему только в пустой выбранной базе, атомарно с меткой приложения. */
static int initialize_empty(SqliteVolume *volume)
{
    int objects = -1;
    return scalar(volume, "SELECT count(*) FROM sqlite_schema", &objects) && objects == 0 &&
        dvm_sqlite_exec(volume,
            "CREATE TABLE dvm_files("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "parent INTEGER REFERENCES dvm_files(id) ON DELETE RESTRICT,"
            "name TEXT NOT NULL COLLATE BINARY,"
            "directory INTEGER NOT NULL CHECK(directory IN (0,1)),"
            "modified INTEGER NOT NULL DEFAULT (unixepoch()),"
            "data BLOB,"
            "CHECK((directory=1 AND data IS NULL) OR (directory=0 AND typeof(data)='blob')),"
            "UNIQUE(parent,name)) STRICT;"
            "INSERT INTO dvm_files(id,name,directory) VALUES(1,'.',1);"
            "PRAGMA application_id=0x44564d46;"
            "PRAGMA user_version=1;");
}


/* EN: Validate a DVMF database or initialize it when the host allowed writes.
 * RU: Проверить базу DVMF либо создать её, если хост разрешил запись. */
static int verify_schema(SqliteVolume *volume)
{
    int tag = 0, version = 0;
    const char *begin = volume->writable ? "BEGIN IMMEDIATE" : "BEGIN";
    if (!dvm_sqlite_exec(volume, begin))
    {
        return 0;
    }
    int found = scalar(volume, "PRAGMA application_id", &tag) &&
        scalar(volume, "PRAGMA user_version", &version);
    int valid = found && ((tag == DVM_SQLITE_APPLICATION_ID && version == DVM_SQLITE_VERSION) ||
        (volume->writable && !tag && !version && initialize_empty(volume)));
    SqliteNode root;
    valid = valid && dvm_sqlite_node(volume, 1, &root) == FVM_OK && root.directory && !strcmp(root.name, ".");
    return dvm_sqlite_end(volume, valid ? FVM_OK : FVM_ERROR) == FVM_OK;
}


/* EN: Open a borrowed path using the selected SQLite VFS. Retain the optional
 * parent until database close. Return an owned provider or a static error.
 * RU: Открыть путь через выбранный SQLite VFS. Удерживать необязательный
 * родительский каталог до закрытия базы. Вернуть провайдер либо статическую ошибку. */
DVM_Provider *dvm_sqlite_open_volume(const char *file, const char *vfs, DVM_Anchor *parent,
    int writable, int local_code, const char **error)
{
    SqliteVolume *volume = calloc(1, sizeof(*volume));
    *error = "cannot allocate SQLite volume";
    if (!volume)
    {
        return NULL;
    }
    volume->lock = fvm_port_sync_create();
    if (!volume->lock)
    {
        free(volume);
        return NULL;
    }
    volume->references = 1;
    volume->writable = writable;
    volume->local_code = local_code;
    if (parent && !dvm_anchor_retain(parent))
    {
        dvm_sqlite_release(volume);
        return NULL;
    }
    volume->parent = parent;
    int policy = writable ? SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE : SQLITE_OPEN_READONLY;
    *error = "cannot open SQLite database";
    if (sqlite3_open_v2(file, &volume->db, policy | SQLITE_OPEN_FULLMUTEX, vfs) != SQLITE_OK ||
        (writable && sqlite3_db_readonly(volume->db, "main") != 0) ||
        sqlite3_db_config(volume->db, SQLITE_DBCONFIG_DEFENSIVE, 1, NULL) != SQLITE_OK ||
        sqlite3_db_config(volume->db, SQLITE_DBCONFIG_TRUSTED_SCHEMA, 0, NULL) != SQLITE_OK ||
        sqlite3_busy_handler(volume->db, sqlite_busy, NULL) != SQLITE_OK ||
        !dvm_sqlite_exec(volume, "PRAGMA foreign_keys=ON"))
    {
        dvm_sqlite_release(volume);
        return NULL;
    }
    sqlite3_progress_handler(volume->db, 1000, sqlite_progress, NULL);
    if (verify_schema(volume))
    {
        DVM_Provider *provider = dvm_sqlite_root(volume, 1);
        dvm_sqlite_release(volume);
        *error = "cannot create SQLite filesystem provider";
        return provider;
    }
    int tag = 0, tables = 0;
    if (!writable && scalar(volume, "PRAGMA application_id", &tag) && tag != DVM_SQLITE_APPLICATION_ID &&
        scalar(volume, "SELECT count(*) FROM sqlite_schema WHERE name='sqlar' AND type='table'", &tables) && tables == 1)
    {
        *error = "cannot index SQLite Archive (SQLar)";
        return dvm_sqlar_provider(volume);
    }
    *error = "expected an empty SQLite database or a DisVM filesystem database (DVMF)";
    dvm_sqlite_release(volume);
    return NULL;
}


/* EN: Open an explicitly host-selected database with SQLite's ordinary pathname policy.
 * RU: Открыть явно выбранную хостом базу со штатными правилами путей SQLite. */
DVM_Provider *dvm_volume_sqlite(const char *file, int writable, const char **error)
{
    return dvm_sqlite_open_volume(file, NULL, NULL, writable, 1, error);
}
