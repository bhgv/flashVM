/* Copyright (c) 2026 bhgv
 * EN: Read compiler inputs through the owning DisVM namespace.
 * RU: Чтение входов компилятора через пространство имён DisVM.
 */
#define _POSIX_C_SOURCE 200809L
#include "limbo.h"
#include "interface_source.h"
#include "workspace_io.h"
#include "workspace_source.h"
#include <signal.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/resource.h>
#include <sys/socket.h>

#ifdef LIMBO_EMBEDDED
#include "embedded_internal.h"
#else
static int delegated; /* Set once before the retained CLI starts parsing. */
#endif


/* EN/RU: See workspace_source.h. / См. workspace_source.h. */
int limbo_workspace_enable(void)
{
#ifdef LIMBO_EMBEDDED
    return 1;
#else
    int type = 0;
    socklen_t size = sizeof(type);
    struct rlimit limit;
    if (getsockopt(0, SOL_SOCKET, SO_TYPE, &type, &size) || type != SOCK_STREAM ||
        getrlimit(RLIMIT_FSIZE, &limit))
    {
        return 0;
    }
    if (limit.rlim_cur > LIMBO_WORKSPACE_FILE)
    {
        limit.rlim_cur = LIMBO_WORKSPACE_FILE;
    }
    if (setrlimit(RLIMIT_FSIZE, &limit) || signal(SIGXFSZ, SIG_IGN) == SIG_ERR)
    {
        return 0;
    }
    delegated = 1;
    return 1;
#endif
}


/* EN/RU: See workspace_source.h. / См. workspace_source.h. */
int limbo_workspace_enabled(void)
{
#ifdef LIMBO_EMBEDDED
    return 1;
#else
    return delegated;
#endif
}


/* EN/RU: See workspace_source.h. / См. workspace_source.h. */
void limbo_workspace_error(const char *path, int line, long offset, const char *text)
{
    if (!limbo_workspace_enabled() || !path || path[0] != '/' || line <= 0 ||
        offset < -1 || offset > (long)LIMBO_WORKSPACE_FILE)
    {
        return;
    }
    size_t path_size = strlen(path);
    size_t text_size = strlen(text);
    if (path_size >= LIMBO_WORKSPACE_PATH || strpbrk(path, "\r\n") || !text_size ||
        text_size > LIMBO_WORKSPACE_FILE)
    {
        return;
    }
#ifdef LIMBO_EMBEDDED
    limbo_embedded_diagnostic(path, line, offset, text);
#else
    const char *directory = getenv("TMPDIR");
    int parent = directory && *directory ? open(directory, O_RDONLY | O_DIRECTORY | O_CLOEXEC) : -1;
    if (parent < 0)
    {
        return;
    }
    int fd = openat(parent, LIMBO_WORKSPACE_DIAGNOSTIC, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    if (fd >= 0)
    {
        FILE *report = fdopen(fd, "wb");
        int ok = 0;
        if (report)
        {
            ok = fprintf(report, "%d %ld %zu %zu\n", line, offset + 1, path_size, text_size) > 0 &&
                fwrite(path, 1, path_size, report) == path_size &&
                fwrite(text, 1, text_size, report) == text_size;
            if (fclose(report))
            {
                ok = 0;
            }
        }
        else
        {
            close(fd);
        }
        if (!ok)
        {
            unlinkat(parent, LIMBO_WORKSPACE_DIAGNOSTIC, 0);
        }
    }
    close(parent);
#endif
}


/* EN: Obtain an owned byte snapshot for path via the private stream. Return
 * NULL and report a detailed error if the input cannot be delivered.
 * RU: Получить собственную копию path из закрытого потока. Вернуть NULL
 * с причиной, если исходник не удалось получить. */
static unsigned char *workspace_bytes(char *path, uint32_t *length)
{
    size_t count = strlen(path);
    if (!count || count >= LIMBO_WORKSPACE_PATH || strpbrk(path, "\r\n"))
    {
        werrstr("invalid workspace input path");
        return NULL;
    }
#ifdef LIMBO_EMBEDDED
    unsigned char *bytes = malloc(LIMBO_WORKSPACE_FILE + 1U);
    if (!bytes)
    {
        fatal("could not allocate workspace input");
    }
    uint32_t size = limbo_embedded_read(path, bytes);
#else
    uint32_t size = (uint32_t)count;
    if (limbo_workspace_number(0, &size, 0) != 1 ||
        limbo_workspace_transfer(0, path, count, 0) != 1 ||
        limbo_workspace_number(0, &size, 1) != 1)
    {
        werrstr("workspace input connection closed");
        return NULL;
    }
#endif
    if (size > LIMBO_WORKSPACE_FILE)
    {
#ifdef LIMBO_EMBEDDED
        free(bytes);
#endif
        if (size == LIMBO_WORKSPACE_ABSENT)
        {
            werrstr("workspace input not found");
        }
        else if (size == LIMBO_WORKSPACE_LIMIT)
        {
            werrstr("workspace input exceeds 2 MiB");
        }
        else
        {
            werrstr("workspace input could not be read");
        }
        return NULL;
    }
#ifndef LIMBO_EMBEDDED
    unsigned char *bytes = malloc(size ? size : 1);
    if (!bytes || limbo_workspace_transfer(0, bytes, size, 1) != 1)
    {
        free(bytes);
        fatal("could not receive workspace input");
    }
#endif
    *length = size;
    return bytes;
}


/* EN/RU: See workspace_source.h. / См. workspace_source.h. */
Biobuf *limbo_workspace_open(char *path, int include)
{
    if (!limbo_workspace_enabled())
    {
        return include ? limbo_interface_include(path) : Bopen(path, OREAD);
    }
    uint32_t length;
    unsigned char *bytes = workspace_bytes(path, &length);
    if (!bytes)
    {
        return NULL;
    }
    StyxRpcDisBytes data = {bytes, length};
    int kind = include ? limbo_interface_path(path) : 0;
    Biobuf *input = kind ? limbo_interface_from_bytes(data, kind) : limbo_interface_snapshot(data);
    free(bytes);
    return input;
}
