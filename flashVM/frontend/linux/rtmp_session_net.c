/* Copyright (c) 2026 bhgv
 * EN: Connect an admitted Linux TCP peer and give librtmp its worker-owned socket.
 * RU: Подключать допущенный TCP-адрес в Linux и передавать сокет потоку librtmp.
 */
#define _POSIX_C_SOURCE 200809L
#include "rtmp_session_internal.h"
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>


/* EN: Install a separately owned descriptor so the owner can interrupt I/O
 * even if librtmp retires its own descriptor first.
 * RU: Установить отдельный дескриптор для отмены ввода-вывода,
 * даже если librtmp уже закрыл свой дескриптор. */
static int enable_interrupt(FVM_RTMPSlot *slot, int fd)
{
    const int copy = fcntl(fd, F_DUPFD_CLOEXEC, 0);
    int enabled = 0;
    if (copy < 0)
    {
        return 0;
    }
    SDL_LockMutex(slot->owner->lock);
    if (!slot->cancel)
    {
        slot->interrupt = copy;
        enabled = 1;
    }
    SDL_UnlockMutex(slot->owner->lock);
    if (!enabled)
    {
        close(copy);
    }
    return enabled;
}


/* EN: Withdraw the descriptor before closing it. The owner never sees a recycled fd.
 * RU: Снять опубликованный дескриптор до закрытия, исключив работу с повторно занятым fd. */
static void disable_interrupt(FVM_RTMPSlot *slot)
{
    int fd;
    SDL_LockMutex(slot->owner->lock);
    fd = slot->interrupt;
    slot->interrupt = FVM_RTMP_SESSION_NO_SOCKET;
    SDL_UnlockMutex(slot->owner->lock);
    if (fd >= 0)
    {
        close(fd);
    }
}


/* EN: Connect one resolved IP address before deadline, observing owner cancellation.
 * Return the connected descriptor to the caller, which assumes socket ownership.
 * RU: Подключить один IP-адрес до истечения времени с учётом отмены.
 * При успехе передать дескриптор вызывающему. */
static int connect_address(FVM_RTMPSlot *slot, const struct addrinfo *address, Uint32 started)
{
    struct timeval limit;
    struct pollfd ready;
    socklen_t error_size = sizeof(int);
    int error = 0, connected = 0;
    const int fd = socket(address->ai_family, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (fd < 0)
    {
        return FVM_RTMP_SESSION_NO_SOCKET;
    }
    if (enable_interrupt(slot, fd))
    {
        connected = connect(fd, address->ai_addr, address->ai_addrlen) == 0;
        if (!connected && errno == EINPROGRESS)
        {
            ready.fd = fd;
            ready.events = POLLOUT;
            while (SDL_GetTicks() - started < FVM_RTMP_SESSION_START_MS)
            {
                const int state = poll(&ready, 1, FVM_RTMP_SESSION_WAIT_MS);
                if (state > 0)
                {
                    connected = getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &error_size) == 0 && !error &&
                        !(ready.revents & (POLLERR | POLLHUP | POLLNVAL));
                    break;
                }
                if (state < 0 && errno != EINTR)
                {
                    break;
                }
            }
        }
        limit.tv_sec = FVM_RTMP_SESSION_IO_SECONDS;
        limit.tv_usec = 0;
        if (connected && fcntl(fd, F_SETFL, 0) == 0 &&
            setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit)) == 0 &&
            setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof(limit)) == 0)
        {
            return fd;
        }
        disable_interrupt(slot);
    }
    close(fd);
    return FVM_RTMP_SESSION_NO_SOCKET;
}


/* EN: See rtmp_session_internal.h. / RU: См. rtmp_session_internal.h. */
int fvm_rtmp_socket_open(FVM_RTMPReceiver *receiver)
{
    char host[FVM_RTMP_HOST_MAX + 1U], port[6]; /* A DNS/IP name and a 16-bit decimal port. */
    FVM_RTMPAddress address;
    AVal name, url, app, empty = {0, 0};
    struct addrinfo hints, *resolved, *candidate;
    sigset_t signals;
    int fd = FVM_RTMP_SESSION_NO_SOCKET;
    const Uint32 started = SDL_GetTicks();
    RTMP *link;
    sigemptyset(&signals);
    sigaddset(&signals, SIGPIPE);
    if (pthread_sigmask(SIG_BLOCK, &signals, 0) != 0)
    {
        return 0;
    }
    link = RTMP_Alloc();
    if (!link)
    {
        return 0;
    }
    RTMP_Init(link);
    receiver->link = link;
    memcpy(receiver->url, receiver->slot->endpoint, strlen(receiver->slot->endpoint) + 1);
    if (!fvm_rtmp_address(receiver->url, strlen(receiver->url), &address))
    {
        return 0;
    }
#ifndef FVM_DESKTOP_RTMP_TLS
    if (address.tls)
    {
        return 0;
    }
#endif
    name.av_val = (char *)address.host;
    name.av_len = (int)address.host_size;
    url.av_val = receiver->url;
    url.av_len = (int)strlen(receiver->url);
    app.av_val = (char *)address.app;
    app.av_len = (int)address.app_size;
    RTMP_SetupStream(link, RTMP_PROTOCOL_RTMP, &name, address.port, &empty, &empty, &url,
        &empty, &empty, &app, &empty, &empty, 0, &empty, &empty, &empty, 0, 0, 0,
        FVM_RTMP_SESSION_IO_SECONDS);
    memcpy(host, address.host, address.host_size);
    host[address.host_size] = 0;
    sprintf(port, "%u", address.port);
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = address.ipv6 ? AF_INET6 : AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_NUMERICSERV | (address.ipv6 ? AI_NUMERICHOST : 0);
    if (getaddrinfo(host, port, &hints, &resolved) != 0)
    {
        return 0;
    }
    for (candidate = resolved; candidate && SDL_GetTicks() - started < FVM_RTMP_SESSION_START_MS;
        candidate = candidate->ai_next)
    {
        fd = connect_address(receiver->slot, candidate, started);
        if (fd >= 0)
        {
            break;
        }
    }
    freeaddrinfo(resolved);
    if (fd < 0)
    {
        return 0;
    }
    link->m_sb.sb_socket = fd;
#ifdef FVM_DESKTOP_RTMP_TLS
    if (address.tls)
    {
        const int secure = fvm_rtmp_tls_open(receiver, fd, host);
        if (secure < 0)
        {
            return 0;
        }
        link->m_sb.sb_socket = secure;
    }
#endif
    link->m_bSendCounter = 1;
    return RTMP_Connect1(link, 0);
}


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
void fvm_rtmp_socket_close(FVM_RTMPReceiver *receiver)
{
    disable_interrupt(receiver->slot);
    if (receiver->link)
    {
        RTMP_Close(receiver->link);
        RTMP_Free(receiver->link);
    }
#ifdef FVM_DESKTOP_RTMP_TLS
    fvm_rtmp_tls_free(receiver);
#endif
}


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
int fvm_rtmp_socket_ready(FVM_RTMPReceiver *receiver)
{
    struct pollfd ready;
    int status;
    if (receiver->link->m_sb.sb_size > 0)
    {
        return 1;
    }
    ready.fd = RTMP_Socket(receiver->link);
    ready.events = POLLIN;
    status = poll(&ready, 1, FVM_RTMP_SESSION_WAIT_MS);
    return status < 0 && errno == EINTR ? 0 : status;
}
