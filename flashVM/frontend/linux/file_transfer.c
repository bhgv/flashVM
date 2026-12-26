/* Copyright (c) 2026 bhgv
 * EN: Execute approved same-origin HTTP file transfers using bounded native resources.
 * RU: Выполнять одобренные передачи файлов HTTP в пределах источника и выделенных ресурсов.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* Declare Linux O_TMPFILE and the descriptor-relative filesystem calls. */
#endif
#include "file_transfer.h"
#include "../common/http_redirect.h"
#include "flashvm/avm1_file_reference.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define FVM_FILE_PART_OVERHEAD 2048U /* Largest allowed multipart headers and footers. */
#define FVM_FILE_IO_CHUNK 65536U     /* Check cancellation and filesystem results every 64 KiB. */
#define FVM_FILE_HTTP_SUCCESS 200U   /* First successful HTTP response. */
#define FVM_FILE_HTTP_REDIRECTION 300U /* First response outside successful HTTP status. */
#define FVM_FILE_FD_LINK_BYTES 48U      /* /proc/self/fd prefix, decimal int and terminator. */


/* EN/RU: See file_transfer.h. / См. file_transfer.h. */
int fvm_file_transfer_route(FVM_FileTransfer *job, const char *source, const char *url, const char *grant)
{
#if defined(FVM_DESKTOP_SOCKET_HTTP) || defined(FVM_DESKTOP_HTTP)
    FVM_SocketURL origin, dest, chosen;
    if (!job->fetch || !source || !*source || !url || !*url ||
        fvm_socket_url_resolve(source, 0, &origin) != FVM_OK ||
        fvm_socket_url_resolve(url, origin.canonical, &dest) != FVM_OK || !fvm_http_same_origin(&origin, &dest) ||
        (grant && (fvm_socket_url_resolve(grant, 0, &chosen) != FVM_OK || !fvm_http_same_origin(&origin, &chosen))))
    {
        return 0;
    }
    strcpy(job->source, origin.canonical);
    strcpy(job->target, dest.canonical);
    strcpy(job->authority, dest.tls ? "https://" : "http://");
    strcat(job->authority, dest.authority);
    return 1;
#else
    (void)job;
    (void)source;
    (void)url;
    (void)grant;
    return 0;
#endif
}


/* EN: Compare snapshots from the same authorized descriptor to reject changed input.
 * RU: Сверить снимки одного разрешённого дескриптора, отклоняя изменённые данные. */
static int same_file(const struct stat *a, const struct stat *b)
{
    return a->st_dev == b->st_dev && a->st_ino == b->st_ino && a->st_size == b->st_size &&
        a->st_mtim.tv_sec == b->st_mtim.tv_sec && a->st_mtim.tv_nsec == b->st_mtim.tv_nsec &&
        a->st_ctim.tv_sec == b->st_ctim.tv_sec && a->st_ctim.tv_nsec == b->st_ctim.tv_nsec;
}


/* EN/RU: See file_transfer.h. / См. file_transfer.h. */
int fvm_file_grant_open(FVM_FileGrant *grant, const struct stat *observed, const char *path, const char *display,
                        const char *origin, unsigned long token)
{
    int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW);
    struct stat state;
    if (fd < 0)
    {
        return 0;
    }
    if (fstat(fd, &state) || !S_ISREG(state.st_mode) || !same_file(observed, &state) ||
        state.st_size < 0 || state.st_size > (off_t)FVM_FILE_TRANSFER_LIMIT ||
        strlen(display) > FVM_FILE_NAME_BYTES || strlen(origin) > FVM_DESKTOP_MAX_LOCATION)
    {
        close(fd);
        return 0;
    }
    grant->fd = fd;
    grant->identity = state;
    grant->token = token;
    grant->prompted = 0;
    strcpy(grant->name, display);
    strcpy(grant->origin, origin);
    return 1;
}


/* EN/RU: See file_transfer.h. / См. file_transfer.h. */
void fvm_file_grant_close(FVM_FileGrant *grant)
{
    if (grant->token)
    {
        close(grant->fd);
        grant->fd = -1;
        grant->token = 0;
    }
}


/* EN/RU: See file_transfer.h. / См. file_transfer.h. */
int fvm_file_transfer_upload(FVM_FileTransfer *job, const FVM_FileGrant *grant)
{
    job->fd = fcntl(grant->fd, F_DUPFD_CLOEXEC, 0);
    if (job->fd < 0)
    {
        return 0;
    }
    job->identity = grant->identity;
    strcpy(job->name, grant->name);
    return 1;
}


/* EN/RU: See file_transfer.h. / См. file_transfer.h. */
int fvm_file_transfer_local(FVM_FileTransfer *job, const FVM_FileGrant *grant, const char *source)
{
    if (!job || !grant || !grant->token || grant->fd < 0 || !source || !*source ||
        strcmp(grant->origin, source) || job->operation != FVM_AVM1_FILE_LOAD || job->fd >= 0 ||
        !fvm_file_transfer_upload(job, grant))
    {
        return 0;
    }
    strcpy(job->source, grant->origin);
    strcpy(job->target, "flashvm:approved-local-read");
    return 1;
}


/* EN/RU: See file_transfer.h. / См. file_transfer.h. */
int fvm_file_transfer_download(FVM_FileTransfer *job, const char *path)
{
    const char *base = path && path[0] == '/' ? strrchr(path, '/') : 0;
    char directory[FVM_DESKTOP_MAX_LOCATION + 1U];
    size_t size;
    struct stat existing;
    if (!base || !base[1] || !strcmp(base + 1, ".") || !strcmp(base + 1, "..") ||
        strlen(base + 1) > FVM_FILE_NAME_BYTES || strpbrk(base + 1, "\\:"))
    {
        return 0;
    }
    size = base == path ? 1U : (size_t)(base - path);
    if (size >= sizeof(directory))
    {
        return 0;
    }
    memcpy(directory, path, size);
    directory[size] = 0;
    job->directory = open(directory, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (job->directory < 0)
    {
        return 0;
    }
    if (!fstatat(job->directory, base + 1, &existing, AT_SYMLINK_NOFOLLOW) || errno != ENOENT)
    {
        close(job->directory);
        job->directory = -1;
        return 0;
    }
    strcpy(job->name, base + 1);
    return 1;
}


/* EN: Generate an unpredictable ASCII nonce for a body boundary.
 * RU: Создать непредсказуемую последовательность ASCII для границы формы. */
static int nonce(char text[FVM_FILE_NONCE_BYTES])
{
    static const char digits[] = "0123456789abcdef";
    unsigned char bytes[FVM_FILE_RANDOM_BYTES];
    int fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
    size_t i;
    ssize_t used;
    if (fd < 0)
    {
        return 0;
    }
    do
    {
        used = read(fd, bytes, sizeof(bytes));
    } while (used < 0 && errno == EINTR);
    close(fd);
    if (used != (ssize_t)sizeof(bytes))
    {
        return 0;
    }
    for (i = 0; i < sizeof(bytes); ++i)
    {
        text[i * 2] = digits[bytes[i] / 16U];
        text[i * 2 + 1] = digits[bytes[i] % 16U];
    }
    text[FVM_FILE_NONCE_BYTES - 1U] = 0;
    return 1;
}


/* EN: Poll the transfer worker's cancellation latch without touching the VM.
 * RU: Проверить признак отмены рабочего потока без входа в VM. */
static int cancelled(const FVM_NetControl *control)
{
    return control && control->cancelled && control->cancelled(control->userdata);
}


/* EN: Read a byte snapshot and verify that the approved descriptor still describes the same file.
 * RU: Прочитать снимок байтов и убедиться, что разрешённый дескриптор сохранил прежнее состояние. */
static int read_approved(FVM_FileTransfer *job, char *bytes, size_t size, const FVM_NetControl *control)
{
    struct stat current;
    size_t offset = 0;
    if (fstat(job->fd, &current) || !same_file(&job->identity, &current))
    {
        return 0;
    }
    while (offset < size && !cancelled(control))
    {
        const size_t count = size - offset > FVM_FILE_IO_CHUNK ? FVM_FILE_IO_CHUNK : size - offset;
        const ssize_t got = pread(job->fd, bytes + offset, count, (off_t)offset);
        if (got < 0 && errno == EINTR)
        {
            continue;
        }
        if (got <= 0)
        {
            return 0;
        }
        offset += (size_t)got;
    }
    return offset == size && !cancelled(control) && !fstat(job->fd, &current) && same_file(&job->identity, &current);
}


/* EN: Stream job's approved descriptor into sink using its borrowed userdata.
 * The worker checks cancellation through control and checks the grant's snapshot
 * before and after the read. Return a sink error or FVM_ERROR on changed input;
 * the caller provides location/capacity for opaque provenance on success.
 * RU: Передать дескриптор job в sink с заимствованным userdata. Рабочий поток
 * проверяет отмену через control и снимок разрешения до и после чтения.
 * При отказе вернуть ошибку sink или FVM_ERROR; location/capacity предназначены
 * для непрозрачной отметки происхождения при успехе. */
static FVM_Result read_local(FVM_FileTransfer *job, FVM_DesktopWrite sink, void *userdata,
                             char *location, size_t capacity, const FVM_NetControl *control)
{
    char bytes[FVM_FILE_IO_CHUNK];
    struct stat current;
    size_t offset = 0;
    const size_t size = (size_t)job->identity.st_size;
    if (strlen(job->target) >= capacity || fstat(job->fd, &current) || !same_file(&job->identity, &current))
    {
        return FVM_ERROR;
    }
    while (offset < size && !cancelled(control))
    {
        const size_t count = size - offset > sizeof(bytes) ? sizeof(bytes) : size - offset;
        const ssize_t got = pread(job->fd, bytes, count, (off_t)offset);
        FVM_Result result;
        if (got < 0 && errno == EINTR)
        {
            continue;
        }
        if (got <= 0)
        {
            return FVM_ERROR;
        }
        result = sink(bytes, (size_t)got, userdata);
        if (result != FVM_OK)
        {
            return result;
        }
        offset += (size_t)got;
    }
    if (offset != size || cancelled(control) || fstat(job->fd, &current) || !same_file(&job->identity, &current))
    {
        return FVM_ERROR;
    }
    strcpy(location, job->target);
    return FVM_OK;
}


/* EN: Encode Flash Player 8 multipart fields. Borrow the bounded result only through the HTTP call.
 * RU: Закодировать поля multipart Flash Player 8. Заимствовать результат только на время HTTP-вызова. */
static FVM_Result upload(FVM_FileTransfer *job, FVM_DesktopWrite sink, void *userdata, char *location,
                         size_t capacity, const FVM_NetControl *control)
{
    char boundary[FVM_FILE_NONCE_BYTES];
    char mime[FVM_FILE_NONCE_BYTES + 40U];
    char name[FVM_FILE_NAME_BYTES + 1U];
    char *body;
    size_t i, head, tail;
    size_t size = (size_t)job->identity.st_size;
    FVM_AVM1DataHeader header;
    FVM_Result result = FVM_ERROR;
    if (!nonce(boundary))
    {
        return FVM_ERROR;
    }
    for (i = 0; job->name[i]; ++i)
    {
        unsigned char ch = (unsigned char)job->name[i];
        name[i] = ch < 32U || ch == 127U || ch == '"' ? '_' : (char)ch;
    }
    name[i] = 0;
    body = (char *)malloc(size + FVM_FILE_PART_OVERHEAD);
    if (!body)
    {
        return FVM_OUT_OF_MEMORY;
    }
    head = (size_t)sprintf(body, "--%s\r\nContent-Disposition: form-data; name=\"Filename\"\r\n\r\n%s\r\n"
        "--%s\r\nContent-Disposition: form-data; name=\"%s\"; filename=\"%s\"\r\n"
        "Content-Type: application/octet-stream\r\n\r\n", boundary, name, boundary, job->field[0] ? job->field : "Filedata", name);
    if (read_approved(job, body + head, size, control))
    {
        tail = (size_t)sprintf(body + head + size, "\r\n--%s\r\nContent-Disposition: form-data; name=\"Upload\"\r\n"
            "\r\nSubmit Query\r\n--%s--\r\n", boundary, boundary);
        sprintf(mime, "multipart/form-data; boundary=%s", boundary);
        header.name = "Content-Type";
        header.value = mime;
        job->http.request.method = FVM_AVM1_DATA_POST;
        job->http.request.body = body;
        job->http.request.body_size = head + size + tail;
        job->http.request.headers = &header;
        job->http.request.header_count = 1;
        result = job->fetch(job->target, job->source, sink, userdata, location, capacity, control, &job->http);
        job->http.request.body = 0;
        job->http.request.headers = 0;
    }
    free(body);
    return result;
}


/* EN: Track a download's private file and the transfer framework's byte meter.
 * RU: Передать дескриптор временного файла и счётчик байтов рабочего потока. */
typedef struct FVM_FileSink
{
    int fd;                  /* Borrowed private output descriptor. */
    FVM_DesktopWrite meter;  /* Borrowed transfer buffer and progress reporter. */
    void *userdata;         /* Opaque meter state. */
} FVM_FileSink;


/* EN: Write bytes to the private file and report progress only after success.
 * RU: Записать байты во временный файл и сообщить прогресс после успеха. */
static FVM_Result write_file(const void *data, size_t length, void *userdata)
{
    FVM_FileSink *sink = (FVM_FileSink *)userdata;
    const char *bytes = (const char *)data;
    size_t offset = 0;
    while (offset < length)
    {
        const ssize_t pushed = write(sink->fd, bytes + offset, length - offset);
        if (pushed < 0 && errno == EINTR)
        {
            continue;
        }
        if (pushed <= 0)
        {
            return FVM_ERROR;
        }
        offset += (size_t)pushed;
    }
    return sink->meter(data, length, sink->userdata);
}


/* EN: Download into a private file adjacent to the authorized destination. Publication stays on the owner.
 * RU: Скачать во временный файл рядом с разрешённым назначением. Публикация остаётся у владельца. */
static FVM_Result download(FVM_FileTransfer *job, FVM_DesktopWrite sink, void *userdata, char *location,
                           size_t capacity, const FVM_NetControl *control)
{
    FVM_FileSink file;
    FVM_Result result;
    job->fd = openat(job->directory, ".", O_WRONLY | O_TMPFILE | O_CLOEXEC, 0600);
    if (job->fd < 0)
    {
        return FVM_ERROR;
    }
    file.fd = job->fd;
    file.meter = sink;
    file.userdata = userdata;
    job->http.request.method = FVM_AVM1_DATA_GET;
    result = job->fetch(job->target, job->source, write_file, &file, location, capacity, control, &job->http);
    if (result == FVM_OK && fsync(file.fd))
    {
        result = FVM_ERROR;
    }
    return result;
}


/* EN: Execute one authorized file transfer entirely on the native worker.
 * RU: Выполнить разрешённую передачу полностью в нативном рабочем потоке. */
static FVM_Result perform(const char *reference, const char *base, FVM_DesktopWrite sink, void *userdata,
                          char *location, size_t capacity, const FVM_NetControl *control, void *state)
{
    FVM_FileTransfer *job = (FVM_FileTransfer *)state;
    FVM_Result result;
    (void)reference;
    (void)base;
    if (job->operation == FVM_AVM1_FILE_LOAD)
    {
        return read_local(job, sink, userdata, location, capacity, control);
    }
    if (job->operation == FVM_AVM1_FILE_SAVE)
    {
        return fvm_file_transfer_save_worker(job, sink, userdata, location, capacity, control);
    }
    job->http.request.struct_size = sizeof(job->http.request);
    job->http.request.url = job->target;
    job->http.request.url_size = strlen(job->target);
    result = job->operation == FVM_AVM1_FILE_UPLOAD ? upload(job, sink, userdata, location, capacity, control) :
        download(job, sink, userdata, location, capacity, control);
    return result == FVM_OK && (job->http.status < FVM_FILE_HTTP_SUCCESS || job->http.status >= FVM_FILE_HTTP_REDIRECTION) ?
        FVM_ERROR : result;
}


/* EN/RU: See file_transfer.h. / См. file_transfer.h. */
FVM_Result fvm_file_transfer_start(FVM_FileTransfer *job)
{
    FVM_DesktopTransferOptions options;
    fvm_desktop_transfer_options_init(&options);
    options.fetch = perform;
    options.userdata = job;
    options.max_bytes = FVM_FILE_TRANSFER_LIMIT;
    job->http.policy.max_redirects = 0;
    job->http.curl_default_get = 0;
    return fvm_desktop_transfer_begin_timed(job->target, job->source, &options, job->http.policy.total_ms, &job->worker);
}


/* EN/RU: See file_transfer.h. / См. file_transfer.h. */
int fvm_file_transfer_publish(FVM_FileTransfer *job)
{
    char source[FVM_FILE_FD_LINK_BYTES];
    if (job->fd < 0)
    {
        return 0;
    }
    sprintf(source, "/proc/self/fd/%d", job->fd);
    return linkat(AT_FDCWD, source, job->directory, job->name, AT_SYMLINK_FOLLOW) == 0;
}


/* EN/RU: See file_transfer.h. / См. file_transfer.h. */
void fvm_file_transfer_close(FVM_FileTransfer *job)
{
    fvm_desktop_transfer_release(job->worker);
    job->worker = 0;
    if (job->fd >= 0)
    {
        close(job->fd);
        job->fd = -1;
    }
    if (job->directory >= 0)
    {
        close(job->directory);
        job->directory = -1;
    }
    free(job->save_bytes);
    job->save_bytes = 0;
    job->save_size = 0;
    job->http.status = 0;
}
