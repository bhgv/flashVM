/* Copyright (c) 2026 bhgv
 * EN: Read compiler inputs through the owning DisVM namespace.
 * RU: Чтение входов компилятора через пространство имён DisVM.
 */
#include "limbo.h"
#include "interface_source.h"
#include "workspace_io.h"
#include "workspace_source.h"
#include <signal.h>
#include <sys/resource.h>
#include <sys/socket.h>

static int delegated; /* Set once before the retained CLI starts parsing. */


/* EN/RU: See workspace_source.h. / См. workspace_source.h. */
int limbo_workspace_enable(void)
{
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
}


/* EN/RU: See workspace_source.h. / См. workspace_source.h. */
int limbo_workspace_enabled(void)
{
    return delegated;
}


/* EN: Obtain an owned byte snapshot for path via the private stream. Return
 * NULL and report a detailed error if the input cannot be delivered.
 * RU: Получить собственную копию path из закрытого потока. Вернуть NULL
 * с причиной, если исходник не удалось получить. */
static unsigned char *workspace_bytes(char *path, uint32_t *length)
{
    size_t count = strlen(path);
    uint32_t size = (uint32_t)count;
    if (!count || count >= LIMBO_WORKSPACE_PATH || strpbrk(path, "\r\n"))
    {
        werrstr("invalid workspace input path");
        return NULL;
    }
    if (limbo_workspace_number(0, &size, 0) != 1 ||
        limbo_workspace_transfer(0, path, count, 0) != 1 ||
        limbo_workspace_number(0, &size, 1) != 1)
    {
        werrstr("workspace input connection closed");
        return NULL;
    }
    if (size > LIMBO_WORKSPACE_FILE)
    {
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
    unsigned char *bytes = malloc(size ? size : 1);
    if (!bytes || limbo_workspace_transfer(0, bytes, size, 1) != 1)
    {
        free(bytes);
        fatal("could not receive workspace input");
    }
    *length = size;
    return bytes;
}


/* EN/RU: See workspace_source.h. / См. workspace_source.h. */
Biobuf *limbo_workspace_open(char *path, int include)
{
    if (!delegated)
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
