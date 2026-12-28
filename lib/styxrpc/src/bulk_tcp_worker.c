/* Copyright (c) 2026 bhgv
 * EN: Establish a cancellable dedicated TCP carrier for a bulk data worker.
 * RU: Установить отдельное TCP-соединение с отменой для потока данных.
 */
#define _GNU_SOURCE
#include "bulk_tcp_internal.h"
#include <arpa/inet.h>
#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>


/* EN/RU: See bulk_tcp_internal.h. / См. bulk_tcp_internal.h. */
int styxrpc_bulk_tcp_address(StyxRpcBulkTcp *end, const char *address)
{
    struct sockaddr_in ip4 = {.sin_family = AF_INET};
    if (inet_pton(AF_INET, address, &ip4.sin_addr) == 1)
    {
        memcpy(&end->address, &ip4, sizeof(ip4));
        end->address_size = sizeof(ip4);
        return 1;
    }
    struct sockaddr_in6 ip6 = {.sin6_family = AF_INET6};
    if (inet_pton(AF_INET6, address, &ip6.sin6_addr) == 1)
    {
        memcpy(&end->address, &ip6, sizeof(ip6));
        end->address_size = sizeof(ip6);
        return 1;
    }
    return 0;
}


/* EN: Return monotonic milliseconds or -1 on clock failure.
 * RU: Вернуть монотонное время в миллисекундах либо -1 при сбое часов. */
static int64_t now_ms(void)
{
    struct timespec time;
    return clock_gettime(CLOCK_MONOTONIC, &time) ? -1 :
        (int64_t)time.tv_sec * 1000 + time.tv_nsec / 1000000;
}


/* EN/RU: See bulk_tcp_internal.h. / См. bulk_tcp_internal.h. */
int64_t styxrpc_bulk_tcp_deadline(const StyxRpcBulkTcp *end)
{
    int64_t now = now_ms();
    return now < 0 ? -1 : now + end->config.idle_ms;
}


/* EN/RU: See bulk_tcp_internal.h. / См. bulk_tcp_internal.h. */
int styxrpc_bulk_tcp_ready(const StyxRpcBulkTcp *end, int fd, short events, int64_t deadline)
{
    struct pollfd waits[] = {{.fd = fd, .events = events}, {.fd = end->wake, .events = POLLIN}};
    while (!__atomic_load_n(&end->stop, __ATOMIC_ACQUIRE))
    {
        int64_t now = now_ms();
        if (now < 0 || deadline <= now)
        {
            return 0;
        }
        int64_t remaining = deadline - now;
        int result = poll(waits, 2, remaining > INT_MAX ? INT_MAX : (int)remaining);
        if (result > 0)
        {
            return !waits[1].revents && !__atomic_load_n(&end->stop, __ATOMIC_ACQUIRE) &&
                (waits[0].revents & (events | POLLHUP | POLLERR));
        }
        if (result == 0 || errno != EINTR)
        {
            return 0;
        }
    }
    return 0;
}


/* EN/RU: See bulk_tcp_internal.h. / См. bulk_tcp_internal.h. */
int styxrpc_bulk_tcp_listen(StyxRpcBulkTcp *end)
{
    int fd = socket(end->address.ss_family, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (fd < 0)
    {
        return -1;
    }
    struct sockaddr_storage bound;
    socklen_t size = sizeof(bound);
    if (bind(fd, (struct sockaddr *)&end->address, end->address_size) ||
        listen(fd, SOMAXCONN) || getsockname(fd, (struct sockaddr *)&bound, &size))
    {
        close(fd);
        return -1;
    }
    end->tcp_port = bound.ss_family == AF_INET ? ntohs(((struct sockaddr_in *)&bound)->sin_port) :
        ntohs(((struct sockaddr_in6 *)&bound)->sin6_port);
    return fd;
}


/* EN: Connect to the negotiated port on the configured peer. Return an owned
 * nonblocking fd or -1. Cancellation interrupts the wait.
 * RU: Подключиться к согласованному порту заданного узла. Вернуть свой
 * неблокирующий fd либо -1. Отмена прерывает ожидание. */
static int dial(const StyxRpcBulkTcp *end, int64_t deadline)
{
    if (__atomic_load_n(&end->stop, __ATOMIC_ACQUIRE))
    {
        return -1;
    }
    struct sockaddr_storage address = end->address;
    if (address.ss_family == AF_INET)
    {
        ((struct sockaddr_in *)&address)->sin_port = htons((uint16_t)end->tcp_port);
    }
    else
    {
        ((struct sockaddr_in6 *)&address)->sin6_port = htons((uint16_t)end->tcp_port);
    }
    int fd = socket(address.ss_family, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (fd < 0 || !connect(fd, (struct sockaddr *)&address, end->address_size))
    {
        return fd;
    }
    int failure;
    socklen_t size = sizeof(failure);
    if ((errno == EINPROGRESS || errno == EINTR) &&
        styxrpc_bulk_tcp_ready(end, fd, POLLOUT, deadline) &&
        !getsockopt(fd, SOL_SOCKET, SO_ERROR, &failure, &size) && !failure)
    {
        return fd;
    }
    close(fd);
    return -1;
}


/* EN: Accept and authenticate a peer within one listener budget. Rejected
 * connections never reach a data callback and do not consume the offer.
 * RU: Принять и проверить пару за один срок слушателя. Отвергнутые
 * соединения не вызывают колбэки данных и не расходуют предложение. */
static SSL *accept_tls(StyxRpcBulkTcp *end, int64_t deadline, int *out)
{
    int listener = end->worker_listener;
    while (styxrpc_bulk_tcp_ready(end, listener, POLLIN, deadline))
    {
        int fd = accept4(listener, NULL, NULL, SOCK_CLOEXEC | SOCK_NONBLOCK);
        if (fd < 0)
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR || errno == ECONNABORTED)
            {
                continue;
            }
            break;
        }
        SSL *tls = styxrpc_bulk_tls_open(end, fd, deadline);
        if (tls)
        {
            *out = fd;
            return tls;
        }
        close(fd);
    }
    return NULL;
}


/* EN: Run the transport on the worker, delivering no payload before TLS or after cancellation.
 * RU: Обслужить транспорт в работнике. Данные выдаются после TLS и до отмены. */
static int run(StyxRpcBulkTcp *end)
{
    int64_t deadline = styxrpc_bulk_tcp_deadline(end);
    int fd = -1;
    SSL *tls = NULL;
    if (deadline >= 0)
    {
        if (end->config.produce)
        {
            fd = dial(end, deadline);
            if (fd >= 0)
            {
                tls = styxrpc_bulk_tls_open(end, fd, deadline);
            }
        }
        else
        {
            tls = accept_tls(end, deadline, &fd);
        }
    }
    if (end->worker_listener >= 0)
    {
        close(end->worker_listener);
    }
    int good = tls && styxrpc_bulk_tls_move(end, tls, fd);
    SSL_free(tls);
    if (fd >= 0)
    {
        close(fd);
    }
    return good;
}


/* EN/RU: See bulk_tcp_internal.h. / См. bulk_tcp_internal.h. */
void *styxrpc_bulk_tcp_worker(void *arg)
{
    StyxRpcBulkTcp *end = arg;
    sigset_t blocked;
    int good = 0;
    if (!sigemptyset(&blocked) && !sigaddset(&blocked, SIGPIPE) &&
        !pthread_sigmask(SIG_BLOCK, &blocked, NULL))
    {
        good = run(end);
    }
    else if (end->worker_listener >= 0)
    {
        close(end->worker_listener);
    }
    pthread_mutex_lock(&end->lock);
    if (!__atomic_load_n(&end->stop, __ATOMIC_ACQUIRE))
    {
        end->outcome = good ? BULK_TCP_ENDED : BULK_TCP_FAILED;
    }
    pthread_mutex_unlock(&end->lock);
    if (end->config.notify)
    {
        end->config.notify(end->config.state);
    }
    return NULL;
}
