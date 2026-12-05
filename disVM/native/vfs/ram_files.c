/* Copyright (c) 2026 bhgv
 * EN: Publish immutable RAM files atomically and serve independent native read cursors.
 * RU: Публиковать неизменяемые файлы в памяти целиком и обслуживать отдельные курсоры чтения.
 */
#include "ram_files.h"
#include "cancel.h"
#include "dis_upload.h"
#include "provider_internal.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>


struct DvmRamFile
{
    DvmRamFile *next;      /* Mutable only while reserved. Immutable after publication. */
    unsigned char *bytes; /* Owned data, stable for the provider's lifetime. */
    size_t size;          /* Exact byte count, including zero. */
    uint64_t identity;    /* Per-directory stable file number. */
    unsigned mode;        /* Immutable permissions for this entry. */
    char name[];          /* Complete copied basename. */
};


/* EN: Pending writers stay outside the published view, under the same name lock.
 * RU: Незавершённые записи не входят в опубликованный вид и используют общий замок имён. */
typedef struct RamDirectory
{
    FVM_PortSync *lock;    /* Protects the two list heads and identity allocation. */
    DvmRamFile *files;     /* Newly published entries prepend to this immutable chain. */
    DvmRamFile *pending;   /* Each accepted writer reserves one name. */
    uint64_t identity;    /* Last allocated file identity, with one reserved for dot. */
} RamDirectory;


/* EN: A retained provider pins each cursor's immutable published entries.
 * RU: Удерживаемый провайдер закрепляет неизменяемые записи каждого курсора. */
typedef struct RamCursor
{
    const DvmRamFile *entry; /* Borrowed regular file, or NULL for the directory. */
    const DvmRamFile *next;  /* Directory listing starts at the head observed at open. */
    size_t position;        /* File read/seek offset. */
    int failed;             /* Directory publication failure invalidates listing. */
} RamCursor;


/* EN: Find a name in a borrowed chain while its head is pinned by the directory lock.
 * RU: Найти имя в заимствованном списке под замком каталога. */
static DvmRamFile *find_file(DvmRamFile *head, const char *name)
{
    while (head && strcmp(head->name, name))
    {
        head = head->next;
    }
    return head;
}


/* EN/RU: See ram_files.h. / См. ram_files.h. */
unsigned dvm_ram_file_mode(const char *name)
{
    size_t size = strlen(name);
    return size >= 4 && !strcmp(name + size - 4, ".dis") ? 0555 : 0444;
}


/* EN: Read copied scalar metadata from an immutable entry or from the root at dot.
 * RU: Заполнить метаданные неизменяемой записи или корня в точке. */
static void file_info(const DvmRamFile *file, FVM_FileInfo *out)
{
    uint64_t size = file ? file->size : 0;
    uint64_t identity = file ? file->identity : 1;
    *out = (FVM_FileInfo){0};
    strcpy(out->name, file ? file->name : ".");
    out->length = (FVM_FileNumber64){size >> 32, (uint32_t)size};
    out->identity = (FVM_FileNumber64){identity >> 32, (uint32_t)identity};
    out->mode = file ? file->mode : 0555;
    out->directory = !file;
}


/* EN: Report only the directory and complete files of the borrowed provider.
 * RU: Сообщить о каталоге и полных файлах заимствованного провайдера. */
static FVM_Result ram_info(void *state, const char *path, FVM_FileInfo *out)
{
    if (dvm_cancel_requested(dvm_cancel_current()))
    {
        return FVM_ERROR;
    }
    RamDirectory *dir = state;
    int root = !strcmp(path, ".");
    fvm_port_sync_lock(dir->lock);
    const DvmRamFile *file = root ? NULL : find_file(dir->files, path);
    fvm_port_sync_unlock(dir->lock);
    if (!root && !file)
    {
        return FVM_NOT_FOUND;
    }
    file_info(file, out);
    return FVM_OK;
}


/* EN: Require current read/search rights. Local parsing additionally requires executable mode.
 * RU: Проверить право чтения и обхода. Для местного разбора требуется право исполнения. */
static FVM_Result ram_access(void *state, const char *path, unsigned access)
{
    FVM_FileInfo info;
    FVM_Result status = ram_info(state, path, &info);
    if (status != FVM_OK)
    {
        return status;
    }
    return (access & info.mode) == access ? FVM_OK : FVM_ERROR;
}


/* EN: Stat the exact entry pinned through this already opened cursor.
 * RU: Вернуть метаданные записи, удерживаемой открытым курсором. */
static FVM_Result cursor_info(void *state, FVM_FileInfo *out)
{
    if (dvm_cancel_requested(dvm_cancel_current()))
    {
        return FVM_ERROR;
    }
    file_info(((RamCursor *)state)->entry, out);
    return FVM_OK;
}


/* EN: Copy at most count bytes from the pinned file and update this cursor.
 * RU: Скопировать до count байт удерживаемого файла и сдвинуть курсор. */
static FVM_Result cursor_read(void *state, void *bytes, size_t count, size_t *received)
{
    RamCursor *cursor = state;
    *received = 0;
    if (!cursor->entry || dvm_cancel_requested(dvm_cancel_current()))
    {
        return FVM_ERROR;
    }
    if (cursor->position >= cursor->entry->size)
    {
        return FVM_OK;
    }
    size_t remaining = cursor->entry->size - cursor->position;
    *received = count < remaining ? count : remaining;
    if (*received)
    {
        memcpy(bytes, cursor->entry->bytes + cursor->position, *received);
        cursor->position += *received;
    }
    return FVM_OK;
}


/* EN: Change the cursor to a nonnegative representable position, including past EOF.
 * RU: Сместить курсор в представимую неотрицательную позицию, в том числе за EOF. */
static FVM_Result cursor_seek(void *state, long offset, int origin, long *position)
{
    RamCursor *cursor = state;
    if (!cursor->entry || origin < 0 || origin > 2 || dvm_cancel_requested(dvm_cancel_current()))
    {
        return FVM_ERROR;
    }
    long base = origin == 0 ? 0 : (long)(origin == 1 ? cursor->position : cursor->entry->size);
    if (offset < -base || offset > LONG_MAX - base)
    {
        return FVM_ERROR;
    }
    *position = base + offset;
    cursor->position = (size_t)*position;
    return FVM_OK;
}


/* EN: Transfer one metadata batch from the directory view captured by this open.
 * RU: Передать порцию списка каталога, захваченного при открытии. */
static FVM_Result cursor_list(void *state, FVM_FileInfo **entries, size_t *count)
{
    RamCursor *cursor = state;
    *entries = NULL;
    *count = 0;
    if (cursor->entry || cursor->failed || dvm_cancel_requested(dvm_cancel_current()))
    {
        return FVM_ERROR;
    }
    if (!cursor->next)
    {
        return FVM_OK;
    }
    FVM_FileInfo *batch = malloc(FVM_FS_BATCH_MAX * sizeof(*batch));
    if (!batch)
    {
        cursor->failed = 1;
        return FVM_OUT_OF_MEMORY;
    }
    while (cursor->next && *count < FVM_FS_BATCH_MAX)
    {
        file_info(cursor->next, &batch[*count]);
        cursor->next = cursor->next->next;
        (*count)++;
    }
    *entries = batch;
    return FVM_OK;
}


/* EN: Prevent listing from silently skipping a batch the caller could not publish.
 * RU: Запретить списку пропускать порцию, которую вызывающий не смог опубликовать. */
static void cursor_abort(void *state)
{
    ((RamCursor *)state)->failed = 1;
}

static const DVM_VfsOps stream = { /* Independent immutable file or directory cursor. */
    .info = cursor_info, .read = cursor_read, .seek = cursor_seek, .list = cursor_list,
    .close = free, .abort_list = cursor_abort
};


/* EN: Open one immutable file or snapshot the published directory chain. No host paths.
 * RU: Открыть неизменяемый файл или захватить список каталога. Без путей хоста. */
static FVM_Result ram_open(void *state, const char *path, const char *mode, DVM_VfsHandle *out)
{
    RamDirectory *dir = state;
    int root = !strcmp(path, ".");
    if (strcmp(mode, "r") || dvm_cancel_requested(dvm_cancel_current()))
    {
        return FVM_ERROR;
    }
    fvm_port_sync_lock(dir->lock);
    const DvmRamFile *head = dir->files;
    const DvmRamFile *file = root ? NULL : find_file(dir->files, path);
    fvm_port_sync_unlock(dir->lock);
    if (!root && !file)
    {
        return FVM_NOT_FOUND;
    }
    RamCursor *cursor = calloc(1, sizeof(*cursor));
    if (!cursor)
    {
        return FVM_OUT_OF_MEMORY;
    }
    cursor->entry = file;
    cursor->next = root ? head : NULL;
    *out = (DVM_VfsHandle){.ops = &stream, .state = cursor, .native_flags =
        DVM_VFS_CANCEL_INFO | DVM_VFS_CANCEL_DATA | DVM_VFS_CANCEL_SEEK | DVM_VFS_CANCEL_LIST | DVM_VFS_CANCEL_CLOSE};
    return FVM_OK;
}


/* EN: Consume all entries after provider pins and open cursors have retired.
 * RU: Освободить записи после ухода всех ссылок провайдера и курсоров. */
static void free_files(DvmRamFile *file)
{
    while (file)
    {
        DvmRamFile *next = file->next;
        free(file->bytes);
        free(file);
        file = next;
    }
}


/* EN: Consume the provider's private directory, including nominally empty reservations.
 * RU: Освободить каталог провайдера, включая незавершённые резервации. */
static void destroy_ram(void *state)
{
    RamDirectory *dir = state;
    free_files(dir->files);
    free_files(dir->pending);
    fvm_port_sync_destroy(dir->lock);
    free(dir);
}

static const DVM_ProviderOps ram_ops = { /* Read-only mount, with local Dis load on executable files. */
    .info = ram_info, .open = ram_open, .destroy = destroy_ram, .access = ram_access,
    .flags = DVM_PROVIDER_STABLE_BIND | DVM_PROVIDER_LOCAL_CODE
};


/* EN/RU: See ram_files.h. / См. ram_files.h. */
DVM_Provider *dvm_ram_files(void)
{
    RamDirectory *dir = calloc(1, sizeof(*dir));
    if (!dir || !(dir->lock = fvm_port_sync_create()))
    {
        free(dir);
        return NULL;
    }
    dir->identity = 1;
    DVM_Provider *root = dvm_provider_create_native(&ram_ops, dir, NULL, 1,
        DVM_PROVIDER_CANCEL_PATH | DVM_PROVIDER_CANCEL_LIST);
    if (!root)
    {
        destroy_ram(dir);
    }
    return root;
}


/* EN/RU: See ram_files.h. / См. ram_files.h. */
DvmRamFile *dvm_ram_reserve(DVM_Provider *root, const char *name)
{
    if (!root || root->ops != &ram_ops || !styxfileuploadname(name))
    {
        return NULL;
    }
    size_t length = strlen(name);
    DvmRamFile *entry = calloc(1, sizeof(*entry) + length + 1);
    if (!entry)
    {
        return NULL;
    }
    memcpy(entry->name, name, length + 1);
    entry->mode = dvm_ram_file_mode(name);
    RamDirectory *dir = root->state;
    fvm_port_sync_lock(dir->lock);
    int available = dir->identity != UINT64_MAX && !find_file(dir->files, name) && !find_file(dir->pending, name);
    if (available)
    {
        entry->identity = ++dir->identity;
        entry->next = dir->pending;
        dir->pending = entry;
    }
    fvm_port_sync_unlock(dir->lock);
    if (!available)
    {
        free(entry);
        return NULL;
    }
    return entry;
}


/* EN: Release the exact reservation from an already locked directory.
 * RU: Убрать точную резервацию из каталога под удерживаемым замком. */
static void unlink_pending(RamDirectory *dir, DvmRamFile *entry)
{
    DvmRamFile **link = &dir->pending;
    while (*link != entry)
    {
        link = &(*link)->next;
    }
    *link = entry->next;
}


/* EN/RU: See ram_files.h. / См. ram_files.h. */
void dvm_ram_publish(DVM_Provider *root, DvmRamFile *entry, void *bytes, size_t size)
{
    RamDirectory *dir = root->state;
    uint64_t identity = entry->identity;
    fvm_port_sync_lock(dir->lock);
    unlink_pending(dir, entry);
    entry->bytes = bytes;
    entry->size = size;
    entry->next = dir->files;
    dir->files = entry;
    fvm_port_sync_unlock(dir->lock);
    changespost(dvm_provider_changes(root), DVM_CHANGE_NAMESPACE | DVM_CHANGE_CONTENT, DVM_CHANGE_RESOURCE, identity);
}


/* EN/RU: See ram_files.h. / См. ram_files.h. */
void dvm_ram_cancel(DVM_Provider *root, DvmRamFile *entry)
{
    if (entry)
    {
        RamDirectory *dir = root->state;
        fvm_port_sync_lock(dir->lock);
        unlink_pending(dir, entry);
        fvm_port_sync_unlock(dir->lock);
        free(entry);
    }
}
