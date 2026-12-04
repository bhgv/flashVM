/* Copyright (c) 2026 bhgv
 * EN: Linux abstract Unix sockets with same-user credential checks.
 * RU: Абстрактные сокеты Unix в Linux с проверкой UID другой стороны.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* Obtain accept4 and ucred declarations. */
#endif
#include "../local_ipc.h"
#include <errno.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define FVM_LOCAL_IPC_BACKLOG 8      /* Pending connection cap per channel. */
#define FVM_LOCAL_IPC_SOCKET_OPTS (SOCK_SEQPACKET | SOCK_NONBLOCK | SOCK_CLOEXEC) /* Atomic packets, no wait or inheritance. */


/* EN: Write a versioned abstract address scoped to this EUID. Return its
 * exact byte count. RU: Записать версионный абстрактный адрес текущего UID
 * и вернуть его точный размер. */
static socklen_t address_for(struct sockaddr_un *address, const unsigned char *key)
{
    static const char prefix[] = "flashvm-local-1"; /* Distinct protocol revision. */
    const uid_t uid = geteuid();
    const size_t key_offset = sizeof(prefix) + sizeof(uid);
    memset(address, 0, sizeof(*address));
    address->sun_family = AF_UNIX;
    memcpy(address->sun_path + 1, prefix, sizeof(prefix) - 1);
    memcpy(address->sun_path + sizeof(prefix), &uid, sizeof(uid));
    memcpy(address->sun_path + key_offset, key, FVM_LOCAL_IPC_KEY_BYTES);
    return (socklen_t)(offsetof(struct sockaddr_un, sun_path) + key_offset + FVM_LOCAL_IPC_KEY_BYTES);
}


/* EN: Verify the connected peer before exchanging any payload.
 * RU: Проверить UID подключённого процесса до обмена данными. */
static int same_user(int fd)
{
    struct ucred info;
    socklen_t size = sizeof(info);
    return getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &info, &size) == 0 &&
        size == sizeof(info) && info.uid == geteuid();
}


/* EN/RU: See local_ipc.h. / См. local_ipc.h. */
int fvm_port_local_ipc_available(void)
{
    struct sockaddr_un address;
    int result = 0;
    const int fd = socket(AF_UNIX, FVM_LOCAL_IPC_SOCKET_OPTS, 0);
    if (fd >= 0)
    {
        memset(&address, 0, sizeof(address));
        address.sun_family = AF_UNIX;
        /* Linux autobinds an unused abstract name when the address has no path. */
        result = bind(fd, (const struct sockaddr *)&address,
                      (socklen_t)offsetof(struct sockaddr_un, sun_path)) == 0;
        close(fd);
    }
    return result;
}


/* EN/RU: See local_ipc.h. / См. local_ipc.h. */
int fvm_port_local_ipc_listen(const unsigned char *key)
{
    struct sockaddr_un address;
    const socklen_t size = address_for(&address, key);
    const int fd = socket(AF_UNIX, FVM_LOCAL_IPC_SOCKET_OPTS, 0);
    if (fd >= 0)
    {
        if (bind(fd, (const struct sockaddr *)&address, size) == 0 && listen(fd, FVM_LOCAL_IPC_BACKLOG) == 0)
        {
            return fd;
        }
        close(fd);
    }
    return FVM_LOCAL_IPC_CLOSED;
}


/* EN/RU: See local_ipc.h. / См. local_ipc.h. */
int fvm_port_local_ipc_open(const unsigned char *key)
{
    struct sockaddr_un address;
    const socklen_t size = address_for(&address, key);
    const int fd = socket(AF_UNIX, FVM_LOCAL_IPC_SOCKET_OPTS, 0);
    if (fd >= 0)
    {
        if (connect(fd, (const struct sockaddr *)&address, size) == 0 && same_user(fd))
        {
            return fd;
        }
        close(fd);
    }
    return FVM_LOCAL_IPC_CLOSED;
}


/* EN/RU: See local_ipc.h. / См. local_ipc.h. */
int fvm_port_local_ipc_accept(int listener)
{
    const int fd = accept4(listener, 0, 0, SOCK_NONBLOCK | SOCK_CLOEXEC);
    if (fd >= 0 && !same_user(fd))
    {
        close(fd);
        return FVM_LOCAL_IPC_CLOSED;
    }
    return fd;
}


/* EN/RU: See local_ipc.h. / См. local_ipc.h. */
int fvm_port_local_ipc_send(int fd, const void *bytes, size_t count)
{
    const ssize_t sent = send(fd, bytes, count, MSG_NOSIGNAL);
    return sent >= 0 && (size_t)sent == count ? FVM_LOCAL_IPC_READY : FVM_LOCAL_IPC_CLOSED;
}


/* EN/RU: See local_ipc.h. / См. local_ipc.h. */
int fvm_port_local_ipc_receive(int fd, void *out, size_t capacity, size_t *count)
{
    const ssize_t size = recv(fd, out, capacity, MSG_TRUNC);
    if (size < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR))
    {
        return FVM_LOCAL_IPC_AGAIN;
    }
    if (size <= 0 || (size_t)size > capacity)
    {
        return FVM_LOCAL_IPC_CLOSED;
    }
    *count = (size_t)size;
    return FVM_LOCAL_IPC_READY;
}


/* EN/RU: See local_ipc.h. / См. local_ipc.h. */
void fvm_port_local_ipc_close(int fd)
{
    close(fd);
}
