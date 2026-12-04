/* Copyright (c) 2026 bhgv
 * EN: Connect verified RTMPS and relay its plaintext stream to librtmp over a socket pair.
 * RU: Установить проверенный RTMPS и передавать librtmp открытый поток через пару сокетов.
 */
#define _POSIX_C_SOURCE 200809L
#include "rtmp_session_internal.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <openssl/err.h>
#include <openssl/ssl.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define FVM_RTMP_TLS_RECORD_BYTES 16384U /* Capacity of one bounded relay buffer per direction. */

/* EN: Own one verified TLS connection and the worker side of the plaintext pair.
 * RU: Владеть проверенным TLS-соединением и рабочей стороной локальной пары. */
struct FVM_RTMPTLS
{
    SSL_CTX *context;   /* Owned trust store and TLS configuration. */
    SSL *ssl;           /* Used only on this relay after the initial handshake. */
    int remote;         /* Owned encrypted TCP socket once the relay starts. */
    int plain;          /* Owned local descriptor opposite the librtmp side. */
    SDL_Thread *thread; /* Relay thread joined before either descriptor is closed. */
};

/* EN: Track one direction of bounded plaintext data and its next TLS poll interest.
 * RU: Учитывать данные одного направления и следующее событие TLS. */
typedef struct FVM_RTMPTLSFlow
{
    unsigned char bytes[FVM_RTMP_TLS_RECORD_BYTES]; /* Buffered plaintext. */
    size_t at;     /* Index of the first remaining byte. */
    size_t left;   /* Remaining bytes or zero when empty. */
    short want;    /* Socket readiness required for the next TLS operation. */
} FVM_RTMPTLSFlow;


/* EN: Report readiness for an interrupted TLS operation, or zero on close/error.
 * RU: Вернуть условие продолжения TLS или ноль при закрытии либо ошибке. */
static short next_event(SSL *ssl, int result)
{
    const int error = SSL_get_error(ssl, result);
    return error == SSL_ERROR_WANT_READ ? POLLIN : error == SSL_ERROR_WANT_WRITE ? POLLOUT : 0;
}


/* EN: Advance the TLS side of either flow by one bounded record operation.
 * RU: Передать или принять одну ограниченную запись TLS. */
static int remote_step(SSL *ssl, FVM_RTMPTLSFlow *flow, int writing)
{
    int size;
    ERR_clear_error();
    if (writing)
    {
        size = SSL_write(ssl, flow->bytes + flow->at, (int)flow->left);
    }
    else
    {
        size = SSL_read(ssl, flow->bytes, sizeof(flow->bytes));
    }
    if (size <= 0)
    {
        flow->want = next_event(ssl, size);
        return flow->want != 0;
    }
    if (writing)
    {
        flow->at += (size_t)size;
        flow->left -= (size_t)size;
        flow->want = POLLOUT;
    }
    else
    {
        flow->at = 0;
        flow->left = (size_t)size;
        flow->want = POLLIN;
    }
    return 1;
}


/* EN: Fill or drain one relay buffer on the nonblocking local socket.
 * RU: Заполнить или освободить буфер через неблокирующий локальный сокет. */
static int plain_step(int fd, FVM_RTMPTLSFlow *flow, int writing)
{
    const ssize_t size = writing ? send(fd, flow->bytes + flow->at, flow->left, MSG_NOSIGNAL) :
        recv(fd, flow->bytes, sizeof(flow->bytes), 0);
    if (size <= 0)
    {
        return size < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR);
    }
    if (writing)
    {
        flow->at += (size_t)size;
        flow->left -= (size_t)size;
    }
    else
    {
        flow->at = 0;
        flow->left = (size_t)size;
    }
    return 1;
}


/* EN: Relay bidirectionally with separate bounded buffers and stop on EOF or shutdown.
 * RU: Передавать данные в обе стороны в ограниченных буферах до EOF или отмены. */
static int bridge(void *opaque)
{
    struct FVM_RTMPTLS *tls = (struct FVM_RTMPTLS *)opaque;
    FVM_RTMPTLSFlow outgoing, incoming;
    struct pollfd ready[2];
    memset(&outgoing, 0, sizeof(outgoing));
    memset(&incoming, 0, sizeof(incoming));
    outgoing.want = POLLOUT;
    incoming.want = POLLIN;
    ready[1].fd = tls->plain;
    for (;;)
    {
        int result, buffered = !incoming.left && incoming.want == POLLIN && SSL_pending(tls->ssl) > 0;
        ready[0].events = (outgoing.left ? outgoing.want : 0) | (incoming.left ? 0 : incoming.want);
        ready[0].fd = ready[0].events ? tls->remote : -1;
        ready[1].events = (outgoing.left ? 0 : POLLIN) | (incoming.left ? POLLOUT : 0);
        result = poll(ready, 2, buffered ? 0 : FVM_RTMP_SESSION_WAIT_MS);
        if (result < 0 && errno == EINTR)
        {
            continue;
        }
        if (result < 0 || (ready[1].revents & (POLLERR | POLLHUP | POLLNVAL)) ||
            (ready[0].revents & (POLLERR | POLLNVAL)))
        {
            break;
        }
        if ((incoming.left && (ready[1].revents & POLLOUT) && !plain_step(tls->plain, &incoming, 1)) ||
            (outgoing.left && (ready[0].revents & outgoing.want) && !remote_step(tls->ssl, &outgoing, 1)) ||
            (!incoming.left && (buffered || (ready[0].revents & (incoming.want | POLLHUP))) &&
             !remote_step(tls->ssl, &incoming, 0)) ||
            (!outgoing.left && (ready[1].revents & POLLIN) && !plain_step(tls->plain, &outgoing, 0)))
        {
            break;
        }
    }
    shutdown(tls->plain, SHUT_RDWR);
    SSL_shutdown(tls->ssl);
    return 0;
}


/* EN: Prepare trust and the identity check before any RTMP bytes can leave fd.
 * RU: Настроить доверие и проверку имени до передачи байтов RTMP по fd. */
static int verify(struct FVM_RTMPTLS *tls, int fd, const char *host, const char *ca)
{
    unsigned char ip[16];
    const int numeric = inet_pton(AF_INET, host, ip) == 1 || inet_pton(AF_INET6, host, ip) == 1;
    tls->context = SSL_CTX_new(TLS_client_method());
    if (!tls->context || !SSL_CTX_set_min_proto_version(tls->context, TLS1_2_VERSION) ||
        !(ca ? SSL_CTX_load_verify_locations(tls->context, ca, 0) : SSL_CTX_set_default_verify_paths(tls->context)))
    {
        return 0;
    }
    SSL_CTX_set_verify(tls->context, SSL_VERIFY_PEER, 0);
    tls->ssl = SSL_new(tls->context);
    return tls->ssl && SSL_set_fd(tls->ssl, fd) &&
        (numeric ? X509_VERIFY_PARAM_set1_ip_asc(SSL_get0_param(tls->ssl), host) :
         (SSL_set_tlsext_host_name(tls->ssl, host) && SSL_set1_host(tls->ssl, host))) && SSL_connect(tls->ssl) == 1;
}


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
int fvm_rtmp_tls_open(FVM_RTMPReceiver *receiver, int fd, const char *host)
{
    struct FVM_RTMPTLS *tls = (struct FVM_RTMPTLS *)calloc(1, sizeof(*tls));
    int pair[2] = {-1, -1};
    struct timeval limit;
    if (!tls)
    {
        return -1;
    }
    limit.tv_sec = FVM_RTMP_SESSION_IO_SECONDS;
    limit.tv_usec = 0;
    if (verify(tls, fd, host, receiver->slot->owner->ca_file) &&
        socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, pair) == 0 &&
        setsockopt(pair[0], SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit)) == 0 &&
        setsockopt(pair[0], SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof(limit)) == 0 &&
        fcntl(pair[1], F_SETFL, O_NONBLOCK) == 0 && fcntl(fd, F_SETFL, O_NONBLOCK) == 0)
    {
        tls->remote = fd;
        tls->plain = pair[1];
        tls->thread = SDL_CreateThread(bridge, "flashvm-rtmps", tls);
        if (tls->thread)
        {
            receiver->tls = tls;
            return pair[0];
        }
    }
    if (pair[0] >= 0)
    {
        close(pair[0]);
        close(pair[1]);
    }
    SSL_free(tls->ssl);
    SSL_CTX_free(tls->context);
    free(tls);
    return -1;
}


/* EN/RU: See rtmp_session_internal.h. / См. rtmp_session_internal.h. */
void fvm_rtmp_tls_free(FVM_RTMPReceiver *receiver)
{
    struct FVM_RTMPTLS *tls = receiver->tls;
    if (tls)
    {
        shutdown(tls->plain, SHUT_RDWR);
        SDL_WaitThread(tls->thread, 0);
        SSL_free(tls->ssl);
        SSL_CTX_free(tls->context);
        close(tls->plain);
        close(tls->remote);
        free(tls);
    }
}
