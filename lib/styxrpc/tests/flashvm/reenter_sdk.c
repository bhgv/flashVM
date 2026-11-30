/* Copyright (c) 2026 bhgv
 * EN: Invoke live Dis scalars from the C SDK, including calls made by reverse file callbacks.
 * RU: Вызовы живых скаляров Dis из SDK C, в том числе из встречных файловых колбэков.
 */
#define _POSIX_C_SOURCE 200809L
#include "styxrpc/module_client.h"
#include "styxrpc/diagnostics.h"
#include "styxrpc/scalar_client.h"
#include "styxrpc/serve.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include "mux/bidir.h"
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CALL_WAIT_MS 4000U /* Pending reply budget in milliseconds. */

typedef struct Peer Peer;

typedef struct ReadFile
{
    Peer *peer;  /* Borrowed for the lifetime of every file fid. */
    int paused;  /* True for the cancellable file, zero for the ordinary answer. */
} ReadFile;

struct Peer
{
    StyxFid *image;     /* Exact borrowed directory, published before callbacks and cleared before close. */
    StyxFid *lease;     /* Owned loader request; kept until any callback borrower has returned. */
    unsigned writes;    /* Number of verified reverse write callbacks, accessed atomically. */
    int paused;        /* Set once the deferred read has started, accessed atomically. */
    int flushed;       /* Set once the reverse read observed a flush, accessed atomically. */
    ReadFile answer;   /* Immutable cookie for answer fids. */
    ReadFile pending;  /* Immutable cookie for paused fids. */
};

static const struct timespec pause_time = {0, 5000000L}; /* Bounded wait poll interval. */

static const StyxRpcNode nodes[] = { /* Immutable reverse VFS tree, indexed by node ID. */
    {{0, "", 0555, 1}, 0, 0, 1},
    {{1, "roundtrip", 0555, 1}, 0, 0, 1},
    {{2, "answer", 0444, 0}, 1, 2, 0},
    {{3, "report", 0222, 0}, 1, 1, 0},
    {{4, "paused", 0444, 0}, 1, 1, 0}
};


/* EN: Copy the immutable node into out for a valid id. Context is unused.
 * RU: Скопировать неизменяемый узел в out по верному id. Context не используется. */
static int node_stat(void *context, uint64_t id, StyxRpcNode *out)
{
    (void)context;
    if (id >= sizeof(nodes) / sizeof(nodes[0]))
    {
        return 0;
    }
    *out = nodes[id];
    return 1;
}


/* EN: Borrow the child at the given directory/index, or NULL at end.
 * RU: Заимствовать потомка по каталогу и индексу либо вернуть NULL в конце. */
static const StyxRpcEntry *node_child(void *context, uint64_t directory, size_t index)
{
    (void)context;
    if (directory == 0 && index == 0)
    {
        return &nodes[1].entry;
    }
    if (directory == 1 && index < 3)
    {
        return &nodes[2 + index].entry;
    }
    return NULL;
}


/* EN: Borrow context in the new fid cookie only for answer reads or report writes.
 * RU: Заимствовать context в состоянии fid только для чтения answer или записи report. */
static int node_open(void *context, uint64_t node, unsigned access, void **cookie)
{
    Peer *peer = context;
    if ((node == 2 || node == 4) && access == STYXRPC_READ)
    {
        *cookie = node == 4 ? &peer->pending : &peer->answer;
        return 1;
    }
    if (node == 3 && access == STYXRPC_WRITE)
    {
        *cookie = peer;
        return 1;
    }
    return 0;
}


/* EN: Call one exact scalar method on the borrowed image and require its expected value.
 * RU: Вызвать точный скаляр на заимствованном образе и сверить ожидаемое значение. */
static int expect(StyxFid *image, const char *name, uint32_t signature, int64_t argument, int64_t expected)
{
    int64_t result;
    const StyxRpcOutcome status = styxrpc_scalar_invoke_at(image, NULL, NULL, name,
        signature, argument, CALL_WAIT_MS, &result);
    if (status != STYXRPC_CALL_OK)
    {
        fprintf(stderr, "%s: scalar call returned outcome %d\n", name, status);
        return 0;
    }
    if (result != expected)
    {
        fprintf(stderr, "%s: incorrect scalar result\n", name);
        return 0;
    }
    return 1;
}


/* EN: Block the deferred read until DisVM flushes it. Borrow peer through return.
 * RU: Удерживать отложенное чтение до flush из DisVM. Заимствовать peer до возврата. */
static int paused_read(Peer *peer)
{
    __atomic_store_n(&peer->paused, 1, __ATOMIC_RELEASE);
    for (unsigned attempt = 0; attempt < 600; ++attempt)
    {
        if (styxrpc_server_io_cancelled())
        {
            __atomic_store_n(&peer->flushed, 1, __ATOMIC_RELEASE);
            break;
        }
        nanosleep(&pause_time, NULL);
    }
    return 0;
}


/* EN: Select only the cancellable file ID for deferred reads. Context is unused.
 * RU: Использовать отложенное чтение только у отменяемого файла. Context не используется. */
static unsigned defer_paused(void *context, uint64_t id)
{
    (void)context;
    return id == 4 ? STYXRPC_READ : 0;
}


/* EN: Tell the forward scalar exchange to stop once its reverse read is staged.
 * RU: Остановить прямой скалярный вызов после запуска встречного чтения. */
static int stop_paused(void *context)
{
    Peer *peer = context;
    return __atomic_load_n(&peer->paused, __ATOMIC_ACQUIRE);
}


/* EN: Fill the two-byte answer only after obtaining nested results on the same image.
 * cookie borrows the peer state, and bytes/used are outputs for this exact read.
 * RU: Заполнить двухбайтовый ответ после вложенных вызовов того же образа.
 * Cookie заимствует состояние peer, bytes и used относятся к текущему чтению. */
static int answer_read(void *cookie, uint64_t offset, void *bytes, size_t capacity, size_t *used)
{
    ReadFile *file = cookie;
    Peer *peer = file->peer;
    if (file->paused)
    {
        return paused_read(peer);
    }
    StyxFid *image = __atomic_load_n(&peer->image, __ATOMIC_ACQUIRE);
    if (offset || capacity < 2 || !image ||
        !expect(image, "ask", STYXRPC_INT_SIGNATURE, 41, 42) ||
        !expect(image, "magnitude", STYXRPC_BIG_SIGNATURE, INT64_MAX - 1, INT64_MAX))
    {
        return 0;
    }
    unsigned char *reply = bytes;
    reply[0] = 42;
    reply[1] = 11;
    *used = 2;
    return 1;
}


/* EN: Confirm the exact byte and use it in another nested call before acknowledging it.
 * RU: Сверить байт и использовать его во вложенном вызове до подтверждения записи. */
static int report_write(void *cookie, uint64_t offset, const void *bytes, size_t count, size_t *used)
{
    Peer *peer = cookie;
    StyxFid *image = __atomic_load_n(&peer->image, __ATOMIC_ACQUIRE);
    const unsigned char *report = bytes;
    if (offset || count != 1 || report[0] != 33 || !image ||
        !expect(image, "ask", STYXRPC_INT_SIGNATURE, report[0], 34))
    {
        return 0;
    }
    __atomic_add_fetch(&peer->writes, 1, __ATOMIC_RELAXED);
    *used = 1;
    return 1;
}

static const StyxRpcTree callbacks = { /* Reverse callbacks run on the C server owner. */
    .files = {.enumerate = node_child, .open = node_open, .read = answer_read, .write = report_write},
    .stat = node_stat
};


/* EN: Take the initialized server on this pthread until the peer disconnects.
 * RU: Принять инициализированный сервер в pthread до отключения второй стороны. */
static void *serve(void *state)
{
    StyxRpcServer *server = state;
    while (styxrpc_server_step(server))
    {
    }
    styxrpc_server_destroy(server);
    return NULL;
}


/* EN: Wait for the borrowed client's peer to start the Dis guest after setting up live loading.
 * RU: Через заимствованный клиент дождаться запуска гостя Dis после настройки живой загрузки. */
static int ready(StyxClient *client)
{
    for (unsigned attempt = 0; attempt < 600; ++attempt)
    {
        size_t used;
        char marker;
        if (styxrpc_vfs_read_at(client, "sdk-done", 0, &marker, 1, &used) == STYXRPC_IO_OK &&
            used == 1 && marker == 'r')
        {
            return 1;
        }
        nanosleep(&pause_time, NULL);
    }
    fputs("DisVM did not announce live-load readiness\n", stderr);
    return 0;
}


/* EN: Cancel after delivery, then confirm DisVM flushed the matching reverse read.
 * RU: Отменить после доставки и подтвердить flush соответствующего встречного чтения. */
static int cancel_call(StyxFid *image, Peer *peer)
{
    int64_t result = 23;
    if (styxrpc_scalar_invoke_at_until(image, NULL, NULL, "ask", STYXRPC_INT_SIGNATURE, -2,
        CALL_WAIT_MS, &result, stop_paused, peer) != STYXRPC_CALL_CANCELLED_UNCERTAIN || result != 23)
    {
        fputs("Expected cancellation after scalar submission\n", stderr);
        return 0;
    }
    for (unsigned attempt = 0; attempt < 600; ++attempt)
    {
        if (__atomic_load_n(&peer->flushed, __ATOMIC_ACQUIRE))
        {
            return 1;
        }
        nanosleep(&pause_time, NULL);
    }
    fputs("DisVM did not flush the reverse scalar read\n", stderr);
    return 0;
}


/* EN: Load the resident and verify nested successes, application failure and recovery.
 * Borrow the client and callback state. Close the owned directory and request.
 * RU: Загрузить модуль и проверить вложенные вызовы, ошибку и повторное использование.
 * Заимствовать клиент и состояние колбэков. Закрыть собственные каталог и запрос. */
static int probe(StyxClient *client, Peer *peer)
{
    StyxFid *image = styxrpc_module_live_open(client, "reenter-library.dis", &peer->lease);
    if (!image)
    {
        fputs("Cannot capture live Dis image\n", stderr);
        return 0;
    }
    const StyxRpcModuleImport methods[] = {
        {.name = "ask", .kind = STYXRPC_MODULE_INT, .signature = STYXRPC_INT_SIGNATURE},
        {.name = "magnitude", .kind = STYXRPC_MODULE_INT, .signature = STYXRPC_BIG_SIGNATURE}
    };
    StyxRpcModuleExports exports;
    int64_t preserved = 19;
    __atomic_store_n(&peer->image, image, __ATOMIC_RELEASE);
    int valid = styxrpc_module_exports_at(image, 1, &exports) == STYXRPC_OK && exports.count == 3 &&
        styxrpc_module_check_at(image, methods, sizeof(methods) / sizeof(methods[0]), 0) == STYXRPC_OK;
    if (!valid)
    {
        fputs("Cannot verify the loaded scalar imports\n", stderr);
    }
    valid = valid && expect(image, "ask", STYXRPC_INT_SIGNATURE, 5, 4216) &&
        expect(image, "magnitude", STYXRPC_BIG_SIGNATURE, INT64_MIN, INT64_MIN + 4211) &&
        styxrpc_scalar_invoke_at(image, NULL, NULL, "ask", STYXRPC_INT_SIGNATURE, -1,
            CALL_WAIT_MS, &preserved) == STYXRPC_CALL_REMOTE_ERROR && preserved == 19 &&
        cancel_call(image, peer) && expect(image, "ask", STYXRPC_INT_SIGNATURE, 100, 101) &&
        __atomic_load_n(&peer->writes, __ATOMIC_RELAXED) == 1;
    if (valid)
    {
        __atomic_store_n(&peer->image, NULL, __ATOMIC_RELEASE);
        styxrpc_vfs_close(image, 0);
        styxrpc_vfs_close(peer->lease, 0);
        peer->lease = NULL;
    }
    return valid;
}


/* EN: Use the inherited stream fd in argv; retire both lanes before joining.
 * RU: Использовать унаследованный потоковый fd из argv и закрыть обе стороны до join. */
int main(int argc, char **argv)
{
    char *end;
    long fd = argc == 2 ? strtol(argv[1], &end, 10) : -1;
    if (fd < 3 || fd > INT_MAX || *end)
    {
        return 2;
    }
    const char *profile = getenv(STYXRPC_DIAGNOSTICS_ENV);
    if (profile && !strcmp(profile, "1"))
    {
        styxrpc_call_diagnostics_enable("sdk");
    }
    Peer peer = {0};
    peer.answer = (ReadFile){&peer, 0};
    peer.pending = (ReadFile){&peer, 1};
    PhyBidir *mux = phybidircreate(phyposixfd((int)fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE), 65536);
    if (!mux)
    {
        return 1;
    }
    StyxRpcServer *server = styxrpc_server_create(phybidirchannel(mux, 0), &callbacks, &peer);
    pthread_t dispatcher;
    if (!server || !styxrpc_server_enable_deferred_io(server, defer_paused) || pthread_create(&dispatcher, NULL, serve, server))
    {
        styxrpc_server_destroy(server);
        phybidirfree(mux);
        return 1;
    }
    StyxClient *client = styxclientmountphy(phybidirchannel(mux, 1), 4096, "reenter-sdk", "", CALL_WAIT_MS, 8);
    size_t count;
    if (!client)
    {
        fputs("Cannot attach C SDK client\n", stderr);
    }
    int valid = client && ready(client) && probe(client, &peer) &&
        styxrpc_vfs_write_at(client, "sdk-done", 0, "1", 1, &count) == STYXRPC_IO_OK && count == 1;
    puts(valid ? "PASS C SDK reentered the same live scalar exports" : "FAIL C SDK live scalar reentry");
    styxclientshutdown(client);
    phybidirfree(mux);
    pthread_join(dispatcher, NULL);
    styxrpc_vfs_close(peer.image, 0);
    styxrpc_vfs_close(peer.lease, 0);
    styxclientfree(client);
    return valid ? 0 : 1;
}
