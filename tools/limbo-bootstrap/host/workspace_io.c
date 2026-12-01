/* Copyright (c) 2026 bhgv
 * EN: Counted file requests over a private Unix stream, with no polling.
 * RU: Запросы файлов с длиной через закрытый Unix-сокет, без опроса.
 */
#include "workspace_io.h"
#include <errno.h>
#include <sys/socket.h>


/* EN/RU: See workspace_io.h. / См. workspace_io.h. */
int limbo_workspace_transfer(int fd, void *bytes, size_t size, int receive)
{
    unsigned char *data = bytes;
    size_t used = 0;
    while (used < size)
    {
        ssize_t part = receive ? recv(fd, data + used, size - used, 0) :
            send(fd, data + used, size - used, MSG_NOSIGNAL);
        if (part > 0)
        {
            used += (size_t)part;
        }
        else if (receive && part == 0)
        {
            return used ? -1 : 0;
        }
        else if (part == 0 || errno != EINTR)
        {
            return -1;
        }
    }
    return 1;
}


/* EN/RU: See workspace_io.h. / См. workspace_io.h. */
int limbo_workspace_number(int fd, uint32_t *value, int receive)
{
    unsigned char data[4];
    if (!receive)
    {
        data[0] = (unsigned char)(*value >> 24);
        data[1] = (unsigned char)(*value >> 16);
        data[2] = (unsigned char)(*value >> 8);
        data[3] = (unsigned char)*value;
    }
    int status = limbo_workspace_transfer(fd, data, sizeof(data), receive);
    if (receive && status == 1)
    {
        *value = ((uint32_t)data[0] << 24) | ((uint32_t)data[1] << 16) |
                 ((uint32_t)data[2] << 8) | data[3];
    }
    return status;
}
