/* Copyright (c) 2026 bhgv
 * EN: SQLite path lookup, directory create, file open and captured roots.
 * RU: Поиск пути, создание каталогов, открытие файлов и закреплённые корни SQLite.
 */
#include "sqlite_volume.h"
#include "vfs/provider_internal.h"
#include "anchor_port.h"
#include <stdlib.h>
#include <string.h>


/* EN: Walk the canonical path from the captured row on the locked connection.
 * RU: Пройти канонический путь от закреплённой строки по соединению под замком. */
static FVM_Result lookup(SqliteRoot *root, const char *path, SqliteNode *node)
{
    if (dvm_volume_cancelled())
    {
        return FVM_ERROR;
    }
    if (!strcmp(path, "."))
    {
        return dvm_sqlite_node(root->volume, root->id, node);
    }
    char canonical[DVM_NS_PATH_LIMIT];
    if (!dvm_volume_path(path, canonical) || strcmp(path, canonical))
    {
        return FVM_INVALID_ARGUMENT;
    }
    sqlite3_stmt *query = dvm_sqlite_statement(root->volume,
        "SELECT " DVM_SQLITE_ROW " FROM dvm_files WHERE parent=?1 AND name=?2", root->id);
    if (!query)
    {
        return FVM_ERROR;
    }
    FVM_Result status = FVM_OK;
    while (*path)
    {
        if (dvm_volume_cancelled())
        {
            status = FVM_ERROR;
            break;
        }
        size_t length = strcspn(path, "/");
        if (sqlite3_bind_text(query, 2, path, (int)length, SQLITE_STATIC) != SQLITE_OK)
        {
            status = FVM_ERROR;
            break;
        }
        status = dvm_sqlite_row(query, node);
        path += length;
        if (status != FVM_OK || !*path)
        {
            break;
        }
        if (!node->directory)
        {
            status = FVM_NOT_FOUND;
            break;
        }
        if (sqlite3_reset(query) != SQLITE_OK || sqlite3_bind_int64(query, 1, node->id) != SQLITE_OK)
        {
            status = FVM_ERROR;
            break;
        }
        path++;
    }
    sqlite3_finalize(query);
    return status;
}


/* EN: Find a child on a borrowed provider and publish its current metadata.
 * RU: Найти дочерний узел провайдера и опубликовать его текущие метаданные. */
static FVM_Result sqlite_info(void *state, const char *path, FVM_FileInfo *info)
{
    SqliteRoot *root = state;
    SqliteNode node;
    fvm_port_sync_lock(root->volume->lock);
    FVM_Result status = lookup(root, path, &node);
    fvm_port_sync_unlock(root->volume->lock);
    if (status == FVM_OK)
    {
        dvm_sqlite_node_info(root->volume, &node, info);
    }
    return status;
}


/* EN: Check requested access against the mounted row's permissions.
 * RU: Проверить запрошенные права по метаданным строки и режиму монтирования. */
static FVM_Result sqlite_access(void *state, const char *path, unsigned access)
{
    FVM_FileInfo info;
    FVM_Result status = sqlite_info(state, path, &info);
    return status == FVM_OK && (info.mode & access) != access ? FVM_ERROR : status;
}


/* EN: Insert one new child in the caller's transaction; output is its captured row.
 * RU: Вставить дочерний узел в транзакции вызывающего; вернуть его закреплённую строку. */
static FVM_Result create_node(SqliteRoot *root, const char *path, int directory, SqliteNode *node)
{
    char parent[DVM_NS_PATH_LIMIT] = ".";
    const char *slash = strrchr(path, '/');
    if (slash)
    {
        size_t length = (size_t)(slash - path);
        memcpy(parent, path, length);
        parent[length] = '\0';
    }
    FVM_Result status = lookup(root, parent, node);
    if (status != FVM_OK || !node->directory)
    {
        return status == FVM_OK ? FVM_NOT_FOUND : status;
    }
    SqliteVolume *volume = root->volume;
    sqlite3_stmt *query = dvm_sqlite_statement(volume,
        "INSERT INTO dvm_files(parent,name,directory,data) VALUES(?1,?2,?3,CASE ?3 WHEN 0 THEN x'' END)",
        node->id);
    const char *name = slash ? slash + 1 : path;
    int inserted = query && sqlite3_bind_text(query, 2, name, -1, SQLITE_STATIC) == SQLITE_OK &&
        sqlite3_bind_int(query, 3, directory) == SQLITE_OK && sqlite3_step(query) == SQLITE_DONE;
    sqlite3_finalize(query);
    return inserted ? dvm_sqlite_node(volume, sqlite3_last_insert_rowid(volume->db), node) : FVM_ERROR;
}


/* EN: Truncate the identified ordinary file inside the caller's write transaction.
 * RU: Обнулить указанный обычный файл в транзакции записи вызывающего. */
static FVM_Result truncate_node(SqliteVolume *volume, SqliteNode *node)
{
    sqlite3_stmt *query = dvm_sqlite_statement(volume,
        "UPDATE dvm_files SET data=x'', modified=unixepoch() WHERE id=?1", node->id);
    int ok = query && sqlite3_step(query) == SQLITE_DONE;
    sqlite3_finalize(query);
    return ok ? dvm_sqlite_node(volume, node->id, node) : FVM_ERROR;
}


/* EN: Resolve/create and capture the requested file or directory; adopt no output on failure.
 * RU: Найти/создать и закрепить файл или каталог; не публиковать выход при отказе. */
static FVM_Result sqlite_open(void *state, const char *path, const char *mode, DVM_VfsHandle *output)
{
    SqliteRoot *root = state;
    SqliteVolume *volume = root->volume;
    int directory = !strcmp(mode, "mkdir");
    int exclusive = directory || !strcmp(mode, "wx");
    int truncating = !strcmp(mode, "w");
    int reading = directory || !strcmp(mode, "r") || !strcmp(mode, "rx") || !strcmp(mode, "rw");
    int writing = !directory && (exclusive || truncating || !strcmp(mode, "wo") || !strcmp(mode, "rw"));
    int creating = exclusive || truncating;
    if ((!reading && !writing) || ((creating || writing) && !volume->writable))
    {
        return FVM_ERROR;
    }
    SqliteHandle *handle = calloc(1, sizeof(*handle));
    if (!handle)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_port_sync_lock(volume->lock);
    int transaction = creating && !dvm_volume_cancelled() && dvm_sqlite_exec(volume, "BEGIN IMMEDIATE");
    FVM_Result status = !creating || transaction ? lookup(root, path, &handle->opened) : FVM_ERROR;
    if (transaction && status == FVM_NOT_FOUND)
    {
        status = create_node(root, path, directory, &handle->opened);
    }
    else if (status == FVM_OK && (exclusive || (writing && handle->opened.directory)))
    {
        status = FVM_ERROR;
    }
    else if (status == FVM_OK && truncating)
    {
        status = truncate_node(volume, &handle->opened);
    }
    if (status == FVM_OK && !strcmp(mode, "rx") &&
        !(dvm_volume_mode(path, 0, handle->opened.directory, volume->writable) & 0111))
    {
        status = FVM_ERROR;
    }
    if (transaction)
    {
        status = dvm_sqlite_end(volume, status);
    }
    fvm_port_sync_unlock(volume->lock);
    if (status != FVM_OK)
    {
        free(handle);
        return status;
    }
    handle->volume = volume;
    handle->access = (reading ? FVM_ACCESS_READ : 0) | (writing ? FVM_ACCESS_WRITE : 0);
    *output = (DVM_VfsHandle){.ops = &dvm_sqlite_stream_ops, .state = handle,
        .native_flags = DVM_VFS_CANCEL_DATA | DVM_VFS_CANCEL_INFO | DVM_VFS_CANCEL_SEEK |
                        DVM_VFS_CANCEL_LIST | DVM_VFS_CANCEL_CLOSE};
    return FVM_OK;
}


/* EN: Remove the resolved row in one transaction; the foreign key protects nonempty directories.
 * RU: Удалить найденную строку в транзакции; внешний ключ защищает непустые каталоги. */
static FVM_Result sqlite_remove(void *state, const char *path)
{
    SqliteRoot *root = state;
    SqliteVolume *volume = root->volume;
    if (!volume->writable || !strcmp(path, "."))
    {
        return FVM_UNSUPPORTED;
    }
    SqliteNode node;
    fvm_port_sync_lock(volume->lock);
    FVM_Result status = FVM_ERROR;
    if (!dvm_volume_cancelled() && dvm_sqlite_exec(volume, "BEGIN IMMEDIATE"))
    {
        status = lookup(root, path, &node);
        if (status == FVM_OK)
        {
            sqlite3_stmt *query = dvm_sqlite_statement(volume, "DELETE FROM dvm_files WHERE id=?1", node.id);
            status = query && sqlite3_step(query) == SQLITE_DONE ? FVM_OK : FVM_ERROR;
            sqlite3_finalize(query);
        }
        status = dvm_sqlite_end(volume, status);
    }
    fvm_port_sync_unlock(volume->lock);
    return status;
}


/* EN: Capture one row by identity instead of following a name after deletion and recreation.
 * RU: Закрепить строку по идентификатору, чтобы не перейти к новому узлу после его пересоздания. */
static DVM_Provider *sqlite_capture(void *state, const char *path)
{
    SqliteRoot *root = state;
    SqliteNode node;
    fvm_port_sync_lock(root->volume->lock);
    FVM_Result status = lookup(root, path, &node);
    fvm_port_sync_unlock(root->volume->lock);
    return status == FVM_OK && !dvm_volume_cancelled() ? dvm_sqlite_root(root->volume, node.id) : NULL;
}


/* EN: Consume the owned root and its shared connection reference.
 * RU: Освободить принадлежащий провайдеру корень и ссылку на общее соединение. */
static void sqlite_destroy(void *state)
{
    SqliteRoot *root = state;
    dvm_sqlite_release(root->volume);
    free(root);
}

static const DVM_ProviderOps sqlite_ops = {
    .info = sqlite_info, .open = sqlite_open, .destroy = sqlite_destroy,
    .flags = DVM_PROVIDER_MKDIR | DVM_PROVIDER_LOCAL_CODE, .access = sqlite_access,
};


static const DVM_ProviderOps guest_sqlite_ops = {
    .info = sqlite_info, .open = sqlite_open, .destroy = sqlite_destroy,
    .flags = DVM_PROVIDER_MKDIR, .access = sqlite_access,
};


/* EN: Return an owned provider rooted at the supplied row on a borrowed volume.
 * RU: Вернуть принадлежащий вызывающему провайдер заданной строки заимствованного тома. */
DVM_Provider *dvm_sqlite_root(SqliteVolume *volume, sqlite3_int64 id)
{
    SqliteRoot *root = malloc(sizeof(*root));
    if (!root)
    {
        return NULL;
    }
    *root = (SqliteRoot){.volume = volume, .id = id};
    const DVM_ProviderOps *ops = volume->local_code ? &sqlite_ops : &guest_sqlite_ops;
    DVM_Provider *provider = dvm_provider_create_native(ops, root, sqlite_capture, 1,
        DVM_PROVIDER_CANCEL_PATH | DVM_PROVIDER_CANCEL_LIST | DVM_PROVIDER_CANCEL_CAPTURE);
    if (!provider)
    {
        free(root);
        return NULL;
    }
    fvm_port_sync_lock(volume->lock);
    volume->references++;
    fvm_port_sync_unlock(volume->lock);
    provider->remove = sqlite_remove;
    return provider;
}
