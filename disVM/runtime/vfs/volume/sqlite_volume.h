/* Copyright (c) 2026 bhgv
 * EN: Shared state and transactions for the SQLite filesystem.
 * RU: Состояние и транзакции файловой системы SQLite.
 */
#ifndef DVM_VOLUME_SQLITE_H
#define DVM_VOLUME_SQLITE_H
#include "tree.h"
#include "channel_sync.h"
#include "sqlite3.h"

#define DVM_SQLITE_ROW "id, name, directory, coalesce(length(data),0), modified" /* Metadata query shape. */

typedef struct SqliteVolume
{
    sqlite3 *db; /* Owned connection; serialized across captured roots. */
    FVM_PortSync *lock; /* Protect transactions and provider reference count. */
    size_t references; /* Number of published root objects. */
    int writable; /* Mount allowed to change the database. */
    int local_code; /* Explicit host grant for loading bytecode. */
    DVM_Anchor *parent; /* Retained directory for anchored SQLite paths, if any. */
} SqliteVolume;

typedef struct SqliteNode
{
    sqlite3_int64 id; /* Stable row identity; never reused by operations through the volume. */
    char name[FVM_FS_NAME_MAX]; /* Owned directory entry name. */
    uint64_t size; /* Byte length, or zero for a directory. */
    uint64_t modified; /* UNIX seconds from the database, as bits. */
    int directory; /* One for directory, zero for ordinary file. */
} SqliteNode;

typedef struct SqliteRoot
{
    SqliteVolume *volume; /* Owned reference to the shared connection. */
    sqlite3_int64 id; /* Captured root row. */
} SqliteRoot;

typedef struct SqliteHandle
{
    SqliteVolume *volume; /* Borrowed under the provider reference. */
    SqliteNode opened; /* Captured row identity, independent of later path resolution. */
    long position; /* Independent byte cursor. */
    unsigned access; /* Read/write permissions of the open file. */
    int list_failed; /* An error during directory publication invalidated the cursor. */
    char last[FVM_FS_NAME_MAX]; /* Last published directory entry name, or empty before first batch. */
} SqliteHandle;

extern const DVM_VfsOps dvm_sqlite_stream_ops;

int dvm_sqlite_exec(SqliteVolume *volume, const char *sql);
FVM_Result dvm_sqlite_end(SqliteVolume *volume, FVM_Result status);
sqlite3_stmt *dvm_sqlite_statement(SqliteVolume *volume, const char *sql, sqlite3_int64 id);
FVM_Result dvm_sqlite_row(sqlite3_stmt *query, SqliteNode *node);
FVM_Result dvm_sqlite_node(SqliteVolume *volume, sqlite3_int64 id, SqliteNode *node);
void dvm_sqlite_node_info(SqliteVolume *volume, const SqliteNode *node, FVM_FileInfo *info);
void dvm_sqlite_release(SqliteVolume *volume);
DVM_Provider *dvm_sqlite_root(SqliteVolume *volume, sqlite3_int64 id);
DVM_Provider *dvm_sqlar_provider(SqliteVolume *volume);
DVM_Provider *dvm_sqlite_open_volume(const char *file, const char *vfs, DVM_Anchor *parent,
    int writable, int local_code, const char **error);

#endif
