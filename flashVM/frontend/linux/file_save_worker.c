/* Copyright (c) 2026 bhgv
 * EN: Copy and write approved local SAVE snapshots without network or VM reentry.
 * RU: Копировать и записывать разрешённые локальные снимки SAVE без сети и входа в VM.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* Linux O_TMPFILE / Временный файл без имени. */
#endif
#include "file_transfer.h"
#include "flashvm/avm1_file_reference.h"
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define FVM_SAVE_CHUNK 65536U /* Bounded write/cancel quantum / Шаг записи и отмены. */


/* EN/RU: See file_transfer.h. / См. file_transfer.h. */
FVM_Result fvm_file_transfer_save(FVM_FileTransfer *job, const char *source,
    const unsigned char *data, size_t count)
{
    size_t length;
    unsigned char *copy = 0;
    if (!job || (count && !data) ||
        job->operation != FVM_AVM1_FILE_SAVE || job->target[0] || job->fd >= 0 ||
        job->directory >= 0 || count > FVM_FILE_TRANSFER_LIMIT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    source = source ? source : "";
    length = strlen(source);
    if (length >= sizeof(job->source))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (count)
    {
        copy = (unsigned char *)malloc(count);
        if (!copy)
        {
            return FVM_OUT_OF_MEMORY;
        }
        memcpy(copy, data, count);
    }
    strcpy(job->source, source);
    strcpy(job->target, "flashvm:approved-local-save");
    job->save_bytes = copy;
    job->save_size = count;
    return FVM_OK;
}


/* EN: Ask the native transfer control for cancellation; null means none.
 * RU: Проверить отмену через управление передачей; null означает отсутствие. */
static int cancelled(const FVM_NetControl *control)
{
    return control && control->cancelled && control->cancelled(control->userdata);
}


/* EN/RU: See file_transfer.h. / См. file_transfer.h. */
FVM_Result fvm_file_transfer_save_worker(FVM_FileTransfer *job, FVM_DesktopWrite meter,
    void *userdata, char *location, size_t capacity, const FVM_NetControl *control)
{
    size_t offset = 0;
    if (!job || !meter || !location || job->operation != FVM_AVM1_FILE_SAVE ||
        (job->save_size && !job->save_bytes) || job->fd >= 0 || job->directory < 0 ||
        strlen(job->target) >= capacity || cancelled(control))
    {
        return FVM_INVALID_ARGUMENT;
    }
    job->fd = openat(job->directory, ".", O_WRONLY | O_TMPFILE | O_CLOEXEC, 0600);
    if (job->fd < 0)
    {
        return FVM_ERROR;
    }
    while (offset < job->save_size && !cancelled(control))
    {
        const size_t count = job->save_size - offset > FVM_SAVE_CHUNK ? FVM_SAVE_CHUNK : job->save_size - offset;
        const ssize_t written = write(job->fd, job->save_bytes + offset, count);
        FVM_Result result;
        if (written < 0 && errno == EINTR)
        {
            continue;
        }
        if (written <= 0)
        {
            return FVM_ERROR;
        }
        result = meter(job->save_bytes + offset, (size_t)written, userdata);
        if (result != FVM_OK)
        {
            return result;
        }
        offset += (size_t)written;
    }
    if (offset != job->save_size || cancelled(control) || fsync(job->fd))
    {
        return FVM_ERROR;
    }
    strcpy(location, job->target);
    return FVM_OK;
}
