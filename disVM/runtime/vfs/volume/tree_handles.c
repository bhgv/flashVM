/* Copyright (c) 2026 bhgv
 * EN: Independent file and directory handles on immutable volume indexes.
 * RU: Независимые дескрипторы файлов и каталогов неизменяемых томов.
 */
#include "tree.h"
#include "anchor_port.h"
#include <stdlib.h>
#include <string.h>

typedef struct TreeHandle
{
    DVM_VolumeTree *tree; /* Borrowed under the provider reference held by VFS. */
    const DVM_VolumeEntry *entry; /* Borrowed stable record. */
    void *reader; /* Owned ordinary file reader, NULL for a directory. */
    long position; /* Logical file offset. */
    size_t next; /* Next directory child index. */
    int list_failed; /* Publication failed; the cursor cannot be reused. */
} TreeHandle;


/* EN: Publish metadata for a borrowed index and entry.
 * RU: Опубликовать метаданные записи заимствованного индекса. */
static void entry_info(const DVM_VolumeTree *tree, const DVM_VolumeEntry *entry, FVM_FileInfo *info)
{
    dvm_volume_info(info, entry->path, (uint64_t)(entry - tree->entries) + 1, entry->size,
        entry->modified, entry->mode, entry->directory);
}


/* EN: Read metadata from a borrowed pinned handle into caller storage.
 * RU: Прочитать метаданные закреплённого дескриптора в буфер вызывающего. */
static FVM_Result tree_stream_info(void *state, FVM_FileInfo *info)
{
    const TreeHandle *handle = state;
    if (dvm_volume_cancelled())
    {
        return FVM_ERROR;
    }
    entry_info(handle->tree, handle->entry, info);
    return FVM_OK;
}


/* EN: Read a bounded byte range; advance the logical cursor by confirmed bytes.
 * RU: Прочитать ограниченный диапазон; сдвинуть курсор на подтверждённое число байтов. */
static FVM_Result tree_stream_read(void *state, void *bytes, size_t count, size_t *received)
{
    TreeHandle *handle = state;
    *received = 0;
    if (dvm_volume_cancelled())
    {
        return FVM_ERROR;
    }
    if (!handle->reader)
    {
        return FVM_UNSUPPORTED;
    }
    if ((uint64_t)handle->position >= handle->entry->size || !count)
    {
        return FVM_OK;
    }
    uint64_t remaining = handle->entry->size - (uint64_t)handle->position;
    if (count > 65536)
    {
        count = 65536;
    }
    if (count > remaining)
    {
        count = (size_t)remaining;
    }
    FVM_Result status = handle->tree->reader->read(handle->reader, handle->position, bytes, count, received);
    handle->position += (long)*received;
    return status;
}


/* EN: Seek a borrowed ordinary file handle; directories keep independent list cursors.
 * RU: Изменить смещение файла; каталоги используют отдельные курсоры списка. */
static FVM_Result tree_stream_seek(void *state, long offset, int origin, long *position)
{
    TreeHandle *handle = state;
    if (dvm_volume_cancelled())
    {
        return FVM_ERROR;
    }
    return handle->reader ? dvm_volume_seek(&handle->position, handle->entry->size, offset, origin, position) :
        FVM_UNSUPPORTED;
}


/* EN: Consume one directory batch and transfer it to the caller, or report EOF.
 * RU: Передать вызывающему очередную порцию каталога либо сообщить конец списка. */
static FVM_Result tree_stream_list(void *state, FVM_FileInfo **entries, size_t *count)
{
    TreeHandle *handle = state;
    *entries = NULL;
    *count = 0;
    if (!handle->entry->directory || handle->list_failed || dvm_volume_cancelled())
    {
        return FVM_ERROR;
    }
    if (handle->next == SIZE_MAX)
    {
        return FVM_OK;
    }
    FVM_FileInfo *batch = malloc(FVM_FS_BATCH_MAX * sizeof(*batch));
    if (!batch)
    {
        return FVM_OUT_OF_MEMORY;
    }
    for (; *count < FVM_FS_BATCH_MAX && handle->next != SIZE_MAX; (*count)++)
    {
        const DVM_VolumeEntry *child = &handle->tree->entries[handle->next];
        entry_info(handle->tree, child, &batch[*count]);
        handle->next = child->next;
    }
    *entries = batch;
    return FVM_OK;
}


/* EN: Invalidate a borrowed directory cursor after failed publication.
 * RU: Сделать курсор каталога недействительным после сбоя публикации. */
static void tree_abort_list(void *state)
{
    TreeHandle *handle = state;
    handle->list_failed = 1;
}


/* EN: Consume the handle and any owned backend reader.
 * RU: Освободить дескриптор и принадлежащий ему курсор backend. */
static void tree_stream_close(void *state)
{
    TreeHandle *handle = state;
    if (handle->reader)
    {
        handle->tree->reader->close(handle->reader);
    }
    free(handle);
}

static const DVM_VfsOps tree_stream_ops = {
    .info = tree_stream_info, .read = tree_stream_read, .seek = tree_stream_seek,
    .list = tree_stream_list, .close = tree_stream_close, .abort_list = tree_abort_list,
};


/* EN: Fill caller storage for a borrowed path, or report a missing entry.
 * RU: Заполнить буфер вызывающего для пути либо сообщить об отсутствии записи. */
static FVM_Result tree_info(void *state, const char *path, FVM_FileInfo *info)
{
    DVM_VolumeTree *tree = state;
    if (dvm_volume_cancelled())
    {
        return FVM_ERROR;
    }
    size_t index = dvm_volume_tree_find(tree, path);
    if (index == SIZE_MAX)
    {
        return FVM_NOT_FOUND;
    }
    entry_info(tree, &tree->entries[index], info);
    return FVM_OK;
}


/* EN: Check requested rights on a borrowed path using the published permissions.
 * RU: Проверить запрошенные права пути по опубликованным метаданным. */
static FVM_Result tree_access(void *state, const char *path, unsigned access)
{
    DVM_VolumeTree *tree = state;
    if (dvm_volume_cancelled())
    {
        return FVM_ERROR;
    }
    size_t index = dvm_volume_tree_find(tree, path);
    if (index == SIZE_MAX)
    {
        return FVM_NOT_FOUND;
    }
    return (tree->entries[index].mode & access) == access ? FVM_OK : FVM_ERROR;
}


/* EN: Transfer one independent read handle after checking the path and open mode.
 * RU: Передать независимый дескриптор чтения после проверки пути и режима открытия. */
static FVM_Result tree_open(void *state, const char *path, const char *mode, DVM_VfsHandle *output)
{
    DVM_VolumeTree *tree = state;
    if (dvm_volume_cancelled())
    {
        return FVM_ERROR;
    }
    size_t index = dvm_volume_tree_find(tree, path);
    if (index == SIZE_MAX)
    {
        return FVM_NOT_FOUND;
    }
    const DVM_VolumeEntry *entry = &tree->entries[index];
    if (strcmp(mode, "r") && (strcmp(mode, "rx") || !(entry->mode & 0111)))
    {
        return FVM_ERROR;
    }
    TreeHandle *handle = calloc(1, sizeof(*handle));
    if (!handle)
    {
        return FVM_OUT_OF_MEMORY;
    }
    handle->tree = tree;
    handle->entry = entry;
    handle->next = entry->children;
    if (!entry->directory)
    {
        handle->reader = tree->reader->open(tree->state, entry);
        if (!handle->reader)
        {
            free(handle);
            return FVM_ERROR;
        }
    }
    if (dvm_volume_cancelled())
    {
        tree_stream_close(handle);
        return FVM_ERROR;
    }
    *output = (DVM_VfsHandle){.ops = &tree_stream_ops, .state = handle,
        .native_flags = DVM_VFS_CANCEL_INFO | DVM_VFS_CANCEL_DATA | DVM_VFS_CANCEL_SEEK |
                        DVM_VFS_CANCEL_LIST | DVM_VFS_CANCEL_CLOSE};
    return FVM_OK;
}

static const DVM_ProviderOps tree_ops = {
    .info = tree_info, .open = tree_open, .destroy = dvm_volume_tree_destroy,
    .flags = DVM_PROVIDER_STABLE_BIND | DVM_PROVIDER_LOCAL_CODE, .access = tree_access,
};


static const DVM_ProviderOps guest_tree_ops = {
    .info = tree_info, .open = tree_open, .destroy = dvm_volume_tree_destroy,
    .flags = DVM_PROVIDER_STABLE_BIND, .access = tree_access,
};


/* EN: Finalize the tree and transfer it to a provider on success only.
 * RU: Завершить индекс и передать его провайдеру только при успехе. */
DVM_Provider *dvm_volume_tree_publish(DVM_VolumeTree *tree, int local_code)
{
    return dvm_volume_tree_index(tree) ?
        dvm_provider_create_native(local_code ? &tree_ops : &guest_tree_ops, tree, NULL, 0,
            DVM_PROVIDER_CANCEL_PATH | DVM_PROVIDER_CANCEL_LIST) : NULL;
}
