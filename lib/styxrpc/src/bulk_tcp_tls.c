/* Copyright (c) 2026 bhgv
 * EN: Authenticate one transfer using OpenSSL's TLS 1.3 external PSK API.
 * RU: Аутентифицировать передачу внешним PSK через TLS 1.3 OpenSSL.
 */
#include "bulk_tcp_internal.h"
#include <openssl/err.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>


/* EN: Return an owned TLS 1.3 external-key session, or NULL on OpenSSL failure.
 * RU: Вернуть собственную сессию TLS 1.3 с внешним ключом либо NULL. */
static SSL_SESSION *session(SSL *tls)
{
    const unsigned char cipher_id[] = {0x13, 0x01}; /* TLS_AES_128_GCM_SHA256. */
    const SSL_CIPHER *cipher = SSL_CIPHER_find(tls, cipher_id);
    const StyxRpcBulkTcp *end = SSL_get_app_data(tls);
    SSL_SESSION *psk = SSL_SESSION_new();
    if (!psk || !cipher || !SSL_SESSION_set_protocol_version(psk, TLS1_3_VERSION) ||
        !SSL_SESSION_set_cipher(psk, cipher) ||
        !SSL_SESSION_set1_master_key(psk, end->key, sizeof(end->key)))
    {
        SSL_SESSION_free(psk);
        return NULL;
    }
    return psk;
}


/* EN: Offer the preauthorized identity and key to OpenSSL on the producer.
 * RU: Предоставить OpenSSL согласованный ID и ключ на стороне отправителя. */
static int use_key(SSL *tls, const EVP_MD *digest, const unsigned char **identity,
    size_t *size, SSL_SESSION **psk)
{
    StyxRpcBulkTcp *end = SSL_get_app_data(tls);
    if (digest && EVP_MD_type(digest) != NID_sha256)
    {
        return 0;
    }
    *psk = session(tls);
    *identity = end->identity;
    *size = sizeof(end->identity);
    return *psk != NULL;
}


/* EN: Select the external key for one exact authorized transfer identity.
 * RU: Выбрать внешний ключ для одного точного разрешённого ID передачи. */
static int find_key(SSL *tls, const unsigned char *identity, size_t size, SSL_SESSION **psk)
{
    StyxRpcBulkTcp *end = SSL_get_app_data(tls);
    if (size != sizeof(end->identity) || memcmp(identity, end->identity, size))
    {
        return 0;
    }
    *psk = session(tls);
    return *psk != NULL;
}


/* EN: Wait only for OpenSSL's requested direction under the worker's existing deadline.
 * RU: Ждать только готовность нужного OpenSSL направления в пределах срока работника. */
static int tls_retry(StyxRpcBulkTcp *end, int fd, int error, int64_t deadline)
{
    return (error == SSL_ERROR_WANT_READ || error == SSL_ERROR_WANT_WRITE) &&
        styxrpc_bulk_tcp_ready(end, fd, error == SSL_ERROR_WANT_READ ? POLLIN : POLLOUT, deadline);
}


/* EN: Prepare this stream's TLS context and assign role-specific external PSK callbacks.
 * RU: Подготовить TLS-контекст потока и назначить колбэки внешнего PSK для его роли. */
static SSL *make_tls(StyxRpcBulkTcp *end, int fd)
{
    SSL_CTX *context = SSL_CTX_new(TLS_method());
    if (!context)
    {
        return NULL;
    }
    SSL_CTX_set_session_cache_mode(context, SSL_SESS_CACHE_OFF);
    SSL *tls = NULL;
    if (SSL_CTX_set_min_proto_version(context, TLS1_3_VERSION) &&
        SSL_CTX_set_max_proto_version(context, TLS1_3_VERSION) &&
        SSL_CTX_set_ciphersuites(context, "TLS_AES_128_GCM_SHA256") &&
        SSL_CTX_set_num_tickets(context, 0))
    {
        tls = SSL_new(context);
    }
    SSL_CTX_free(context);
    if (!tls || !SSL_set_fd(tls, fd) || !SSL_set_app_data(tls, end))
    {
        SSL_free(tls);
        return NULL;
    }
    SSL_set_mode(tls, SSL_MODE_ENABLE_PARTIAL_WRITE);
    if (end->config.produce)
    {
        SSL_set_psk_use_session_callback(tls, use_key);
        SSL_set_connect_state(tls);
    }
    else
    {
        SSL_set_psk_find_session_callback(tls, find_key);
        SSL_set_accept_state(tls);
    }
    return tls;
}


/* EN/RU: See bulk_tcp_internal.h. / См. bulk_tcp_internal.h. */
SSL *styxrpc_bulk_tls_open(StyxRpcBulkTcp *end, int fd, int64_t deadline)
{
    SSL *tls = make_tls(end, fd);
    if (!tls)
    {
        return NULL;
    }
    while (!__atomic_load_n(&end->stop, __ATOMIC_ACQUIRE))
    {
        ERR_clear_error();
        int result = SSL_do_handshake(tls);
        if (result == 1 && SSL_session_reused(tls))
        {
            return tls;
        }
        if (result == 1 || !tls_retry(end, fd, SSL_get_error(tls, result), deadline))
        {
            break;
        }
    }
    SSL_free(tls);
    return NULL;
}


/* EN: Transfer one TLS prefix, advancing only after OpenSSL reports bytes.
 * RU: Передать один префикс TLS, засчитывая только байты, подтверждённые OpenSSL. */
static int prefix(StyxRpcBulkTcp *end, SSL *tls, int fd, void *bytes, size_t size, size_t *used)
{
    int64_t deadline = styxrpc_bulk_tcp_deadline(end);
    while (deadline >= 0 && !__atomic_load_n(&end->stop, __ATOMIC_ACQUIRE))
    {
        ERR_clear_error();
        int result = end->config.produce ? SSL_write_ex(tls, bytes, size, used) :
            SSL_read_ex(tls, bytes, size, used);
        if (result == 1)
        {
            return *used && *used <= size;
        }
        if (!tls_retry(end, fd, SSL_get_error(tls, result), deadline))
        {
            break;
        }
    }
    return 0;
}


/* EN: Check that the peer's next event is TLS close_notify, with no trailing byte.
 * RU: Проверить, что после данных пришёл TLS close_notify без лишнего байта. */
static int exact_eof(StyxRpcBulkTcp *end, SSL *tls, int fd)
{
    int64_t deadline = styxrpc_bulk_tcp_deadline(end);
    unsigned char extra;
    while (deadline >= 0 && !__atomic_load_n(&end->stop, __ATOMIC_ACQUIRE))
    {
        ERR_clear_error();
        size_t used;
        int result = SSL_read_ex(tls, &extra, sizeof(extra), &used);
        if (result == 1)
        {
            return 0;
        }
        int error = SSL_get_error(tls, result);
        if (error == SSL_ERROR_ZERO_RETURN)
        {
            return 1;
        }
        if (!tls_retry(end, fd, error, deadline))
        {
            break;
        }
    }
    return 0;
}


/* EN: Complete both directions of authenticated TLS shutdown.
 * RU: Завершить аутентифицированное закрытие TLS в обоих направлениях. */
static int finish(StyxRpcBulkTcp *end, SSL *tls, int fd)
{
    int64_t deadline = styxrpc_bulk_tcp_deadline(end);
    int sent = 0;
    while (deadline >= 0 && !__atomic_load_n(&end->stop, __ATOMIC_ACQUIRE))
    {
        ERR_clear_error();
        int result = SSL_shutdown(tls);
        if (result == 1)
        {
            return 1;
        }
        int error = SSL_get_error(tls, result);
        if (!result && !sent && (SSL_get_shutdown(tls) & SSL_SENT_SHUTDOWN))
        {
            sent = 1;
            continue;
        }
        if (!tls_retry(end, fd, error, deadline))
        {
            break;
        }
    }
    return 0;
}


/* EN: Run the producer into one buffer, preserving the unsent tail on short writes.
 * RU: Заполнять один буфер, сохраняя неотправленный хвост после короткой записи. */
static int produce(StyxRpcBulkTcp *end, SSL *tls, int fd, unsigned char *bytes)
{
    uint64_t remaining = end->config.length;
    while (remaining && !__atomic_load_n(&end->stop, __ATOMIC_ACQUIRE))
    {
        size_t capacity = remaining < end->config.buffer_bytes ? (size_t)remaining : end->config.buffer_bytes;
        size_t size = end->config.produce(end->config.state, bytes, capacity);
        if (!size || size > capacity)
        {
            return 0;
        }
        for (size_t offset = 0; offset < size;)
        {
            size_t used = 0;
            if (!prefix(end, tls, fd, bytes + offset, size - offset, &used))
            {
                return 0;
            }
            offset += used;
        }
        remaining -= size;
    }
    return !remaining;
}


/* EN: Publish each received prefix to the staged sink, then require exact EOF.
 * RU: Передавать принятые префиксы подготавливаемому приёмнику до точного EOF. */
static int consume(StyxRpcBulkTcp *end, SSL *tls, int fd, unsigned char *bytes)
{
    uint64_t remaining = end->config.length;
    while (remaining && !__atomic_load_n(&end->stop, __ATOMIC_ACQUIRE))
    {
        size_t capacity = remaining < end->config.buffer_bytes ? (size_t)remaining : end->config.buffer_bytes;
        size_t used = 0;
        if (!prefix(end, tls, fd, bytes, capacity, &used) ||
            __atomic_load_n(&end->stop, __ATOMIC_ACQUIRE) ||
            !end->config.consume(end->config.state, bytes, used))
        {
            return 0;
        }
        remaining -= used;
    }
    return !remaining && exact_eof(end, tls, fd);
}


/* EN/RU: See bulk_tcp_internal.h. / См. bulk_tcp_internal.h. */
int styxrpc_bulk_tls_move(StyxRpcBulkTcp *end, SSL *tls, int fd)
{
    if (!end->config.length)
    {
        return (end->config.produce || exact_eof(end, tls, fd)) && finish(end, tls, fd);
    }
    size_t capacity = end->config.length < end->config.buffer_bytes ?
        (size_t)end->config.length : end->config.buffer_bytes;
    unsigned char *bytes = malloc(capacity);
    if (!bytes)
    {
        return 0;
    }
    int good = end->config.produce ? produce(end, tls, fd, bytes) : consume(end, tls, fd, bytes);
    free(bytes);
    return good && finish(end, tls, fd);
}
