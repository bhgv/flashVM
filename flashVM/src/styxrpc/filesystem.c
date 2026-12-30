/* Copyright (c) 2026 bhgv
 * EN: Adapt ordinary FlashVM files to the mounted libstyxrpc VFS.
 * RU: Адаптация обычных файлов FlashVM к смонтированной VFS libstyxrpc.
 */
#include "flashvm/styxrpc_filesystem.h"
#include "styxrpc/vfs_client.h"
#include "filesystem_worker.h"
#include "../core/worker_context.h"
#include "../../ports/channel_sync.h"
#include <stdlib.h>
#include <string.h>

#define LIMB_BITS 32U /* Width of a script stat length limb. */

/* EN: Shared stop source, valid for retained file channels even after teardown.
 * RU: Общий источник отмены, действующий и после уничтожения потока. */
struct FVM_StyxRpcWorkerFilesystem
{
    struct StyxClient *session; /* Borrowed by the live context. */
    FVM_Worker *worker;          /* Borrowed until retirement, protected by sync. */
    FVM_PortSync *sync;          /* Owned native mutex, never held over wire I/O. */
    unsigned refs;               /* Binding and exact file references, under sync. */
};


/* EN: Each file owns its exact fid and optionally retains the stop source.
 * RU: Каждый файл владеет точным fid и при наличии удерживает источник отмены. */
typedef struct MountedFile
{
    StyxRpcVfsFile *fid;                      /* Owned exact opened fid. */
    FVM_StyxRpcWorkerFilesystem *binding;     /* Retained stop source or NULL. */
} MountedFile;


typedef struct DirectoryPage
{
    FVM_FsVisit visit; /* Owner's visitor borrowing one live entry. */
    void *state;      /* Borrowed visitor context. */
    FVM_Result status; /* First allocation or publication error from the owner. */
} DirectoryPage;


/* EN: Retain the stop source for one exact opened file; caller holds a reference.
 * RU: Удержать источник отмены для открытого файла; у вызывающего уже есть ссылка. */
static void retain_binding(FVM_StyxRpcWorkerFilesystem *binding)
{
    if (binding)
    {
        fvm_port_sync_lock(binding->sync);
        ++binding->refs;
        fvm_port_sync_unlock(binding->sync);
    }
}


/* EN: Consume one reference. Destroy only when no file or owner can access it.
 * RU: Освободить одну ссылку; уничтожить, когда нет файла или владельца. */
static void release_binding(FVM_StyxRpcWorkerFilesystem *binding)
{
    if (binding)
    {
        int last;
        fvm_port_sync_lock(binding->sync);
        last = --binding->refs == 0;
        fvm_port_sync_unlock(binding->sync);
        if (last)
        {
            fvm_port_sync_destroy(binding->sync);
            free(binding);
        }
    }
}


/* EN: Observe a live worker's stop flag, or reject I/O after owner retirement.
 * The binding is retained throughout this callback; never wait on the wire here.
 * RU: Проверить отмену живого потока или отклонить I/O после отзыва владельца.
 * Привязка удерживается на время колбэка; сетевых ожиданий нет. */
static int binding_stopped(void *state)
{
    FVM_StyxRpcWorkerFilesystem *binding = state;
    int stopped;
    fvm_port_sync_lock(binding->sync);
    stopped = !binding->worker || fvm_worker_cancelled(binding->worker);
    fvm_port_sync_unlock(binding->sync);
    return stopped;
}


/* EN: Map admission, confirmed bytes, and transport failures to ordinary file status.
 * RU: Преобразовать допуск, подтверждённые байты и сбои в обычный статус файла. */
static FVM_Result result(StyxRpcIoOutcome outcome)
{
    return outcome == STYXRPC_IO_OK ? FVM_OK : outcome == STYXRPC_IO_NOT_OPEN ? FVM_NOT_FOUND : FVM_ERROR;
}


/* EN: Open a regular file on the exact mount. Supported modes work on existing files.
 * RU: Открыть обычный файл точного монтирования. Поддерживаемые режимы работают с существующим файлом. */
static FVM_Result open_source(struct StyxClient *session, FVM_StyxRpcWorkerFilesystem *binding,
    const char *path, const char *mode, void **handle)
{
    StyxRpcFileMode access;
    MountedFile *file;
    FVM_Result status;
    if (!strcmp(mode, "r"))
    {
        access = STYXRPC_FILE_READ;
    }
    else if (!strcmp(mode, "wo"))
    {
        access = STYXRPC_FILE_WRITE;
    }
    else if (!strcmp(mode, "rwo") || !strcmp(mode, "rw"))
    {
        access = STYXRPC_FILE_RDWR;
    }
    else
    {
        return FVM_UNSUPPORTED;
    }
    file = calloc(1, sizeof(*file));
    if (!file)
    {
        return FVM_OUT_OF_MEMORY;
    }
    file->binding = binding;
    status = result(styxrpc_vfs_open_until(session, path, access, &file->fid,
        binding ? binding_stopped : NULL, binding));
    if (status == FVM_OK)
    {
        retain_binding(binding);
        *handle = file;
    }
    else
    {
        free(file);
    }
    return status;
}


/* EN: Open on the borrowed main session using the ordinary synchronous contract.
 * RU: Открыть в заимствованной основной сессии по обычному синхронному контракту. */
static FVM_Result open_file(void *session, const char *path, const char *mode, void **handle)
{
    return open_source(session, NULL, path, mode, handle);
}


/* EN: Open in the worker's session, observing its cooperative stop.
 * RU: Открыть в сессии рабочего потока с учётом его кооперативной остановки. */
static FVM_Result open_worker_file(void *state, const char *path, const char *mode, void **handle)
{
    FVM_StyxRpcWorkerFilesystem *binding = state;
    return open_source(binding->session, binding, path, mode, handle);
}


/* EN: Borrow the exact open fid and read across SDK-sized chunks until EOF or failure.
 * RU: Читать с точного открытого fid фрагментами SDK до EOF либо ошибки. */
static FVM_Result read_file(void *handle, long offset, void *bytes, size_t size, size_t *used)
{
    MountedFile *file = handle;
    FVM_Result status = FVM_OK;
    *used = 0;
    while (*used < size)
    {
        size_t count;
        size_t chunk = size - *used;
        if (chunk > STYXRPC_VFS_TRANSFER_MAX)
        {
            chunk = STYXRPC_VFS_TRANSFER_MAX;
        }
        status = result(styxrpc_vfs_file_read_until(file->fid, (uint64_t)offset + *used,
            (unsigned char *)bytes + *used, chunk, &count,
            file->binding ? binding_stopped : NULL, file->binding));
        *used += count;
        if (status != FVM_OK || count != chunk)
        {
            break;
        }
    }
    return status;
}


/* EN: Write consecutive confirmed chunks on the held fid; stop at the first incomplete chunk.
 * RU: Записать последовательные подтверждённые фрагменты через удерживаемый fid до первого неполного. */
static FVM_Result write_file(void *handle, long offset, const void *bytes, size_t size)
{
    MountedFile *file = handle;
    size_t used;
    for (used = 0; used < size;)
    {
        size_t count;
        size_t chunk = size - used;
        if (chunk > STYXRPC_VFS_TRANSFER_MAX)
        {
            chunk = STYXRPC_VFS_TRANSFER_MAX;
        }
        if (styxrpc_vfs_file_write_until(file->fid, (uint64_t)offset + used,
                (const unsigned char *)bytes + used, chunk, &count,
                file->binding ? binding_stopped : NULL, file->binding) != STYXRPC_IO_OK || count != chunk)
        {
            return FVM_ERROR;
        }
        used += count;
    }
    return FVM_OK;
}


/* EN: Get length on the open fid for seek or append; preserve size on errors.
 * RU: Получить длину открытого fid для seek либо дописывания. При ошибке сохранить size. */
static FVM_Result file_size(void *handle, size_t *size)
{
    MountedFile *file = handle;
    StyxRpcFileInfo info;
    FVM_Result status = result(styxrpc_vfs_file_stat_until(file->fid, &info,
        file->binding ? binding_stopped : NULL, file->binding));
    if (status == FVM_OK)
    {
        size_t extent = (size_t)info.length;
        if ((uint64_t)extent != info.length)
        {
            return FVM_UNSUPPORTED;
        }
        *size = extent;
    }
    return status;
}


/* [GC:] EN: Consume one open fid with deferred transport close.
 * RU: Освободить один открытый fid с отложенным закрытием транспорта. */
static void close_file(void *handle)
{
    MountedFile *file = handle;
    styxrpc_vfs_close(file->fid, 1);
    release_binding(file->binding);
    free(file);
}


/* EN: Convert a native metadata record to common file fields.
 * RU: Преобразовать нативную запись метаданных к общим полям файла. */
static void copy_info(FVM_FsInfo *out, const StyxRpcFileInfo *info)
{
    out->length_high = (unsigned long)(info->length >> LIMB_BITS);
    out->length_low = (unsigned long)(uint32_t)info->length;
    out->mode = info->mode;
    out->directory = info->directory;
}


/* EN: Read ordinary path metadata from the exact attached tree.
 * RU: Прочитать обычные метаданные пути из точного смонтированного дерева. */
static FVM_Result stat_source(struct StyxClient *session, FVM_StyxRpcWorkerFilesystem *binding,
    const char *path, FVM_FsInfo *out)
{
    StyxRpcFileInfo info;
    FVM_Result status = result(styxrpc_vfs_stat_until(session, path, &info,
        binding ? binding_stopped : NULL, binding));
    if (status == FVM_OK)
    {
        copy_info(out, &info);
    }
    return status;
}


/* EN: Read metadata in the ordinary synchronous mount.
 * RU: Прочитать метаданные обычного синхронного монтирования. */
static FVM_Result stat_path(void *session, const char *path, FVM_FsInfo *out)
{
    return stat_source(session, NULL, path, out);
}


/* EN: Read metadata in the attached worker tree, observing stop.
 * RU: Прочитать метаданные дерева рабочего потока с учётом остановки. */
static FVM_Result stat_worker_path(void *state, const char *path, FVM_FsInfo *out)
{
    FVM_StyxRpcWorkerFilesystem *binding = state;
    return stat_source(binding->session, binding, path, out);
}


/* EN: Convert and forward one borrowed directory entry. Stop on a visitor error.
 * RU: Преобразовать и передать заимствованную запись каталога, остановиться при ошибке. */
static int visit_entry(void *state, const char *name, const StyxRpcFileInfo *info)
{
    DirectoryPage *page = state;
    FVM_FsInfo entry;
    copy_info(&entry, info);
    page->status = page->visit(page->state, name, &entry);
    return page->status == FVM_OK;
}


/* EN: Visit one page and preserve the visitor's exact error if it stops enumeration.
 * RU: Посетить одну страницу и сохранить точную ошибку остановившего обход колбэка. */
static FVM_Result list_path(void *session, const char *path, size_t skip, size_t limit, FVM_FsVisit visit, void *state)
{
    DirectoryPage page;
    FVM_Result status;
    page.visit = visit;
    page.state = state;
    page.status = FVM_OK;
    status = result(styxrpc_vfs_list(session, path, skip, limit, visit_entry, &page));
    return page.status != FVM_OK ? page.status : status;
}


/* EN/RU: See flashvm/styxrpc_filesystem.h. / См. flashvm/styxrpc_filesystem.h. */
FVM_Result fvm_styxrpc_filesystem_mount(FVM_Context *context, const char *path, struct StyxClient *session)
{
    static const FVM_Filesystem backend = {{read_file, write_file, file_size, close_file}, open_file, stat_path, list_path};
    return session ? fvm_filesystem_mount(context, path, &backend, session) : FVM_INVALID_ARGUMENT;
}


/* EN: Visit one directory page with cooperative cancellation during open and
 * each read. A stopped directory fid is consumed by deferred close.
 * RU: Перечислить страницу с кооперативной отменой при открытии и каждом чтении.
 * Остановленный fid каталога освобождается отложенным закрытием. */
static FVM_Result list_worker_path(void *state, const char *path, size_t skip, size_t limit,
    FVM_FsVisit visit, void *visitor_state)
{
    FVM_StyxRpcWorkerFilesystem *binding = state;
    StyxRpcVfsDir *directory = NULL;
    DirectoryPage page;
    StyxRpcIoOutcome status = styxrpc_vfs_dir_open_until(binding->session, path,
        &directory, binding_stopped, binding);
    page.visit = visit;
    page.state = visitor_state;
    page.status = FVM_OK;
    while (status == STYXRPC_IO_OK && limit)
    {
        int found;
        status = styxrpc_vfs_dir_next_until(directory, skip ? NULL : visit_entry, &page,
            &found, binding_stopped, binding);
        if (status != STYXRPC_IO_OK || !found)
        {
            break;
        }
        if (skip)
        {
            --skip;
        }
        else
        {
            --limit;
        }
    }
    styxrpc_vfs_dir_close(directory, 1);
    return page.status != FVM_OK ? page.status : result(status);
}


/* EN/RU: See filesystem_worker.h. / См. filesystem_worker.h. */
FVM_Result fvm_styxrpc_filesystem_mount_worker(FVM_Context *context, struct StyxClient *session,
    FVM_StyxRpcWorkerFilesystem **out)
{
    static const FVM_Filesystem backend = {
        {read_file, write_file, file_size, close_file}, open_worker_file, stat_worker_path, list_worker_path
    };
    FVM_StyxRpcWorkerFilesystem *binding;
    FVM_Worker *worker = NULL;
    FVM_Result status;
    if (!out || !session || fvm_worker_current(context, &worker) != FVM_OK || !worker)
    {
        return FVM_INVALID_ARGUMENT;
    }
    binding = calloc(1, sizeof(*binding));
    if (!binding)
    {
        return FVM_OUT_OF_MEMORY;
    }
    binding->sync = fvm_port_sync_create();
    if (!binding->sync)
    {
        free(binding);
        return FVM_OUT_OF_MEMORY;
    }
    binding->session = session;
    binding->worker = worker;
    binding->refs = 1;
    status = fvm_filesystem_mount(context, "/", &backend, binding);
    if (status == FVM_OK)
    {
        *out = binding;
    }
    else
    {
        release_binding(binding);
    }
    return status;
}


/* EN/RU: See filesystem_worker.h. / См. filesystem_worker.h. */
void fvm_styxrpc_filesystem_retire_worker(FVM_StyxRpcWorkerFilesystem *binding)
{
    if (binding)
    {
        fvm_port_sync_lock(binding->sync);
        binding->worker = NULL;
        fvm_port_sync_unlock(binding->sync);
        release_binding(binding);
    }
}
