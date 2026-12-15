/* Copyright (c) 2026 bhgv
 * EN: Drive legacy StyxTransport with a bounded POSIX test socket.
 * RU: Подключить последовательный StyxTransport к тестовому сокету с тайм-аутом.
 */
#ifndef STYXRPC_TEST_SERIAL_TRANSPORT_H
#define STYXRPC_TEST_SERIAL_TRANSPORT_H
#include "client.h"
#include <errno.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define SERIAL_TEST_TIMEOUT 4 /* Seconds an individual blocked test callback can wait. */
#ifdef MSG_NOSIGNAL
#define SERIAL_TEST_SEND_FLAGS MSG_NOSIGNAL /* Suppress SIGPIPE per message where supported. */
#else
#define SERIAL_TEST_SEND_FLAGS 0 /* Use SO_NOSIGPIPE instead on platforms that offer it. */
#endif


/* EN: Borrow state and receive one socket fragment into bytes.
 * RU: Заимствовать state и принять часть данных сокета в bytes. */
static long serial_receive(void *state, void *bytes, size_t count)
{
    ssize_t result;
    do
    {
        result = recv(*(int *)state, bytes, count, 0);
    } while (result < 0 && errno == EINTR);
    return (long)result;
}


/* EN: Borrow state and send one fragment of bytes to the test peer.
 * RU: Заимствовать state и отправить часть bytes тестовому узлу. */
static long serial_send(void *state, const void *bytes, size_t count)
{
    ssize_t result;
    do
    {
        result = send(*(int *)state, bytes, count, SERIAL_TEST_SEND_FLAGS);
    } while (result < 0 && errno == EINTR);
    return (long)result;
}


/* EN: Consume the owned socket and allocation. RU: Закрыть сокет и освободить состояние. */
static void serial_close(void *state)
{
    close(*(int *)state);
    free(state);
}


/* EN: Reuse the socket's receive and send deadlines for the next test RPC.
 * RU: Применить тайм-ауты чтения и записи сокета к очередному тестовому RPC. */
static int serial_begin(void *state)
{
    (void)state;
    return 1;
}


/* EN: Consume fd and adopt it as a sequential client with proposal msize.
 * Return the mounted client or null. Only the transport callbacks own fd.
 * RU: Принять fd для последовательного клиента с предложением msize.
 * Вернуть подключённого клиента или null. fd принадлежит колбэкам транспорта. */
static StyxClient *test_serial_mount(int fd, unsigned msize, const char *user)
{
    const struct timeval deadline = {SERIAL_TEST_TIMEOUT, 0};
#if !defined(MSG_NOSIGNAL) && defined(SO_NOSIGPIPE)
    const int enabled = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &enabled, sizeof(enabled)))
    {
        close(fd);
        return NULL;
    }
#endif
    int *state = malloc(sizeof(*state));
    if (!state || setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &deadline, sizeof(deadline)) ||
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &deadline, sizeof(deadline)))
    {
        close(fd);
        free(state);
        return NULL;
    }
    *state = fd;
    const StyxTransport transport = {state, serial_receive, serial_send, serial_close, serial_begin};
    return styxclientmount(&transport, msize, user, "");
}
#endif
