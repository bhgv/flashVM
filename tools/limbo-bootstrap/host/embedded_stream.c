/* Copyright (c) 2026 bhgv
 * EN: Provide private seekable byte streams to the retained compiler and Biobuf.
 * RU: Предоставить компилятору и Biobuf закрытые перематываемые потоки байтов.
 */
#define _GNU_SOURCE
#include "embedded_internal.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { FirstVirtual = 3 }; /* Compiler stdout and stderr are copied to the build log. */


/* EN: Return one admitted compiler-local stream or set a descriptor error.
 * RU: Найти разрешённый поток компилятора или установить ошибку дескриптора. */
static LimboEmbeddedBuffer *stream(int fd)
{
    if (fd >= FirstVirtual && fd < EmbeddedFileCount &&
        limbo_embedded_job->files[fd].bytes)
    {
        return &limbo_embedded_job->files[fd];
    }
    errno = EBADF;
    return NULL;
}


/* EN: Copy an immutable input or reserve one write stream for a named product.
 * RU: Скопировать неизменяемый вход либо зарезервировать поток результата. */
int limbo_embedded_file(const unsigned char *data, size_t size, int product)
{
    for (int fd = FirstVirtual; fd < EmbeddedFileCount; ++fd)
    {
        LimboEmbeddedBuffer *file = &limbo_embedded_job->files[fd];
        if (!file->bytes)
        {
            size_t capacity = product ? 4096 : size;
            unsigned char *bytes = malloc(capacity ? capacity : 1);
            if (!bytes)
            {
                return -1;
            }
            if (size)
            {
                memcpy(bytes, data, size);
            }
            *file = (LimboEmbeddedBuffer){bytes, size, capacity, 0, product};
            return fd;
        }
    }
    errno = EMFILE;
    return -1;
}


/* EN: Read the requested part of a virtual file without moving its cursor.
 * RU: Прочитать часть виртуального файла без перемещения курсора. */
static ssize_t read_at(const LimboEmbeddedBuffer *file, void *target, size_t size, size_t offset)
{
    if (offset >= file->size)
    {
        return 0;
    }
    size_t available = file->size - offset;
    size = size < available ? size : available;
    memcpy(target, file->bytes + offset, size);
    return (ssize_t)size;
}


/* EN: Read a compiler-local descriptor at its current cursor.
 * RU: Прочитать внутренний дескриптор компилятора с текущей позиции. */
ssize_t __wrap_read(int fd, void *target, size_t count)
{
    LimboEmbeddedBuffer *file = stream(fd);
    if (!file)
    {
        return -1;
    }
    ssize_t used = read_at(file, target, count, file->position);
    file->position += (size_t)used;
    return used;
}


/* EN: Read a compiler-local descriptor's positioned extent.
 * RU: Прочитать диапазон внутреннего дескриптора по смещению. */
ssize_t __wrap_pread(int fd, void *target, size_t count, off_t offset)
{
    LimboEmbeddedBuffer *file = stream(fd);
    if (!file || offset < 0)
    {
        return -1;
    }
    return read_at(file, target, count, (size_t)offset);
}


/* EN/RU: Linux large-file spelling. / Linux-вариант для больших файлов. */
ssize_t __wrap_pread64(int fd, void *target, size_t count, off64_t offset)
{
    return __wrap_pread(fd, target, count, (off_t)offset);
}


/* EN: Copy output to the bounded diagnostic log or one staged product.
 * RU: Записать байты в ограниченный журнал либо в буфер результата. */
ssize_t __wrap_write(int fd, const void *source, size_t count)
{
    LimboEmbeddedJob *job = limbo_embedded_job;
    if (fd == 1 || fd == 2)
    {
        char *log = job->result->log;
        size_t room = sizeof(job->result->log) - job->log_size - 1;
        size_t copy = count < room ? count : room;
        memcpy(log + job->log_size, source, copy);
        job->log_size += copy;
        log[job->log_size] = 0;
        return (ssize_t)count;
    }
    LimboEmbeddedBuffer *file = stream(fd);
    if (!file || !file->product || count > LIMBO_WORKSPACE_FILE - file->position)
    {
        errno = EFBIG;
        return -1;
    }
    size_t end = file->position + count;
    if (end > file->capacity)
    {
        size_t capacity = file->capacity * 2;
        if (capacity > LIMBO_WORKSPACE_FILE)
        {
            capacity = LIMBO_WORKSPACE_FILE;
        }
        if (capacity < end)
        {
            capacity = end;
        }
        unsigned char *bytes = realloc(file->bytes, capacity);
        if (!bytes)
        {
            errno = ENOMEM;
            return -1;
        }
        file->bytes = bytes;
        file->capacity = capacity;
    }
    memcpy(file->bytes + file->position, source, count);
    file->position = end;
    if (end > file->size)
    {
        file->size = end;
    }
    return (ssize_t)count;
}


/* EN: Reposition a virtual file within its admitted extent.
 * RU: Изменить позицию виртуального файла в пределах принятого размера. */
off_t __wrap_lseek(int fd, off_t offset, int mode)
{
    LimboEmbeddedBuffer *file = stream(fd);
    if (!file || (mode != SEEK_SET && mode != SEEK_CUR && mode != SEEK_END))
    {
        return -1;
    }
    off_t base = mode == SEEK_SET ? 0 : (off_t)(mode == SEEK_CUR ? file->position : file->size);
    if (offset < -base || offset > (off_t)file->size - base)
    {
        errno = EINVAL;
        return -1;
    }
    file->position = (size_t)(base + offset);
    return (off_t)file->position;
}


/* EN/RU: Linux large-file spelling. / Linux-вариант для больших файлов. */
off64_t __wrap_lseek64(int fd, off64_t offset, int mode)
{
    return __wrap_lseek(fd, (off_t)offset, mode);
}


/* EN: Close a private stream and hand finished products back to the job.
 * RU: Закрыть закрытый поток и передать готовые результаты заданию. */
int __wrap_close(int fd)
{
    LimboEmbeddedBuffer *file = stream(fd);
    if (!file)
    {
        return -1;
    }
    if (file->product)
    {
        LimboEmbeddedBuffer *product = &limbo_embedded_job->products[file->product - 1];
        free(product->bytes);
        *product = *file;
    }
    else
    {
        free(file->bytes);
    }
    memset(file, 0, sizeof(*file));
    return 0;
}


/* EN: Keep the first authored diagnostic in caller-owned storage.
 * RU: Сохранить первое сообщение с исходной координатой у вызывающего. */
void limbo_embedded_diagnostic(const char *path, int line, long offset, const char *text)
{
    LimboEmbeddedResult *result = limbo_embedded_job->result;
    if (!result->line)
    {
        result->line = line;
        result->offset = offset;
        snprintf(result->path, sizeof(result->path), "%s", path);
        snprintf(result->note, sizeof(result->note), "%s", text);
    }
}


/* EN: Biobuf normally installs a process-exit flusher. The build retires
 * after explicit product closes or discards all streams on error.
 * RU: Biobuf обычно ставит обработчик выхода процесса. Сборка явно закрывает
 * потоки результатов либо освобождает все буферы при ошибке. */
int __wrap_atexit(void (*handler)(void))
{
    (void)handler;
    return 0;
}


/* EN: Preserve the driver's source-error result or classify a fatal message.
 * RU: Сохранить статус ошибки исходника либо отметить фатальный сбой. */
void __wrap_exits(const char *message)
{
    const char prefix[] = "fatal limbo compiler error:";
    const char *log = limbo_embedded_job->result->log;
    limbo_embedded_stop(!message || !*message ? LimboEmbeddedOk :
        !strncmp(log, prefix, sizeof(prefix) - 1) ? LimboEmbeddedBackend : LimboEmbeddedSource);
}


/* EN/RU: Immediate CLI retirement. / Немедленный выход штатного драйвера. */
void __wrap__exits(const char *message)
{
    __wrap_exits(message);
}


/* EN/RU: Convert native exit to a job result. / Вернуть статус заданию. */
void __wrap_exit(int status)
{
    limbo_embedded_stop(status ? LimboEmbeddedBackend : LimboEmbeddedOk);
}


/* EN/RU: Convert immediate native exit to a job result. / Завершить задание. */
void __wrap__exit(int status)
{
    __wrap_exit(status);
}


/* EN/RU: Retire a failed compiler job. / Завершить аварийное задание. */
void __wrap_abort(void)
{
    limbo_embedded_stop(LimboEmbeddedBackend);
}

#include "embedded_nohost.inc"
