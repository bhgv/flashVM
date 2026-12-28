/* Copyright (c) 2026 bhgv
 * EN: Check both sides of 9P size negotiation with ordinary file data over TCP.
 * RU: Проверить согласование размеров 9P на обеих сторонах при передаче файла по TCP.
 */
#include <lib9.h>
#include <styx.h>
#include <styxserver.h>
#include "client.h"
#include "server.h"
#include "drivers/posix/fd.h"
#include "drivers/posix/tcp.h"
#include "mux/bidir.h"
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define DATA_NODE 1U                            /* Qid for the fixture's single byte stream. */
#define MINIMUM_SIZE 256U                       /* Smallest message size exercised by the fixture. */
#define SMALL_SIZE 500U                         /* Complete message ceiling for the constrained peer. */
#define SIZE_128_KIB (128U * 1024U)             /* Complete message size for the 128 KiB profile. */
#define SIZE_8_MIB (8U * 1024U * 1024U)         /* Complete message size for the 8 MiB profile. */
#define SIZE_16_MIB (16U * 1024U * 1024U)       /* Complete message size for the 16 MiB profile. */
#define SIZE_32_MIB (32U * 1024U * 1024U)       /* Client offer greater than the 16 MiB server limit. */
#define TAIL_SIZE 31U                           /* Short final transfer after a full request. */
#define WAIT_MS 10000U                          /* One request deadline in this loopback fixture. */
#define CLOSE_WAIT_MS 750U                      /* RPC deadline for the delayed close case. */
#define CARRIER_CAPS (PHY_STREAM | PHY_ORDERED | PHY_RELIABLE) /* Ordered TCP stream. */

typedef struct Fixture
{
    Styxserver server; /* Owned by the dispatcher after starting the thread. */
    uchar *data;       /* Fixture's byte storage, allocated before serving. */
    size_t capacity;   /* Bytes available in data. */
    size_t written;    /* Contiguous confirmed prefix, set by the dispatcher. */
    int delayed_close; /* Fixture delays the open data fid's close beyond the RPC and flush budgets. */
    unsigned closes;   /* Delayed closes done by the dispatcher. */
} Fixture;

static __thread Fixture *owner; /* The fixture whose callbacks the dispatcher is running. */


/* EN: Append the borrowed bytes to this file's exact next offset.
 * RU: Принять заимствованные байты со следующего точного смещения файла. */
static char *write_data(Qid qid, char *bytes, ulong *count, vlong offset)
{
    if (qid.path != DATA_NODE || offset < 0 || (uvlong)offset != owner->written ||
        *count > owner->capacity - owner->written)
    {
        return Ebadarg;
    }
    memcpy(owner->data + owner->written, bytes, *count);
    owner->written += *count;
    return nil;
}


/* EN: Copy up to the requested count from the confirmed prefix at offset.
 * RU: Скопировать со смещения до запрошенного числа подтверждённых байтов. */
static char *read_data(Qid qid, char *bytes, ulong *count, vlong offset)
{
    if (qid.path != DATA_NODE || offset < 0 || (uvlong)offset > owner->written)
    {
        return Ebadarg;
    }
    size_t available = owner->written - (size_t)offset;
    if (*count > available)
    {
        *count = available;
    }
    memcpy(bytes, owner->data + offset, *count);
    return nil;
}


/* EN: Delay the acknowledgement of an open data fid on the dispatcher.
 * The delay exceeds both ordinary deadlines of the paired cleanup regression.
 * RU: Задержать подтверждение закрытия открытого fid в диспетчере.
 * Задержка превосходит оба обычных таймаута парной проверки. */
static char *close_data(Qid qid, int mode)
{
    if (owner->delayed_close && qid.path == DATA_NODE && mode == ORDWR)
    {
        ++owner->closes;
        struct timespec delay = {2, 0};
        while (nanosleep(&delay, &delay) < 0 && errno == EINTR)
        {
        }
    }
    return nil;
}


/* EN: Adopt the fixture's server until its peer disconnects. The caller joins.
 * RU: Обслуживать переданный сервер до обрыва. Поток присоединяет вызывающий. */
static void *serve(void *state)
{
    owner = state;
    while (!styxwait(&owner->server) && !styxprocess(&owner->server))
    {
    }
    styxend(&owner->server);
    return NULL;
}


/* EN: Open two connected TCP descriptors on loopback. The caller owns them on success.
 * RU: Открыть два связанных TCP-дескриптора loopback. При успехе передать вызывающему. */
static int connected(int *client, int *server)
{
    unsigned port;
    int listener = phytcplisten("127.0.0.1", "0", &port);
    if (listener < 0)
    {
        return 0;
    }
    char service[16];
    snprintf(service, sizeof(service), "%u", port);
    *client = phytcpdial("127.0.0.1", service, WAIT_MS);
    *server = *client < 0 ? -1 : phytcpaccept(listener);
    close(listener);
    if (*server < 0 && *client >= 0)
    {
        close(*client);
    }
    return *server >= 0;
}


/* EN: Transfer a full unit and suffix each way on client. If delayed_close
 * is set, also require a new walk after the cancellable delayed Tclunk.
 * RU: Передать блок unit и остаток в обе стороны по client. При delayed_close
 * дополнительно потребовать новый walk после задержанного отменяемого Tclunk. */
static int exchange(StyxClient *client, size_t unit, int delayed_close)
{
    StyxFid *file = client ? styxclientwalk(client, "data") : NULL;
    size_t total = unit + TAIL_SIZE;
    uchar *input = malloc(total);
    uchar *output = malloc(total + 1U);
    int good = file && input && output && styxclientopen(file, ORDWR) && styxclientfidiounit(file) == unit;
    if (good)
    {
        for (size_t i = 0; i < total; ++i)
        {
            input[i] = (uchar)(i ^ (i >> 11) ^ (i >> 19));
        }
        StyxTransfer first, tail;
        styxclientwrite(file, 0, input, total, &first);
        styxclientwrite(file, unit, input + unit, TAIL_SIZE, &tail);
        good = first.success && first.confirmed && !first.uncertain && first.count == unit &&
            tail.success && tail.confirmed && !tail.uncertain && tail.count == TAIL_SIZE;
        if (good)
        {
            styxclientread(file, 0, output, total, &first);
            styxclientread(file, unit, output + unit, TAIL_SIZE + 1U, &tail);
            good = first.success && first.count == unit && tail.success && tail.count == TAIL_SIZE &&
                !memcmp(input, output, total);
        }
    }
    if (delayed_close && good)
    {
        StyxCancel *cancel = styxcancelcreate();
        styxclientclunkcancel(file, cancel);
        file = styxclientwalk(client, "data");
        good = cancel && file;
        styxcancelfree(cancel);
    }
    styxclientclunk(file);
    free(input);
    free(output);
    return good;
}


/* EN: Set the frame ceiling and proposal, then test I/O over TCP or bidir.
 * A nonzero window enables P9MX with a caller-provided server window.
 * delayed_close selects the short request budget and delayed paired close.
 * RU: Задать предел и предложение кадра, проверить TCP либо bidir.
 * Ненулевое окно включает P9MX с заданным окном на сервере.
 * delayed_close включает короткий бюджет RPC и задержку парного закрытия. */
static int run(unsigned ceiling, unsigned proposal, size_t window, int delayed_close)
{
    size_t unit = (ceiling < proposal ? ceiling : proposal) - IOHDRSZ;
    Fixture fixture = {.capacity = unit + TAIL_SIZE, .delayed_close = delayed_close};
    Styxops ops = {.read = read_data, .write = write_data, .close = close_data};
    char config[16];
    snprintf(config, sizeof(config), "%u", ceiling);
    int caller, provider;
    if (setenv("STYX_MSIZE", config, 1) || !connected(&caller, &provider))
    {
        return 0;
    }
    fixture.data = malloc(fixture.capacity);
    RemotePhy *client_phy = phyposixfd(caller, CARRIER_CAPS);
    RemotePhy *server_phy = phyposixfd(provider, CARRIER_CAPS);
    PhyBidir *client_mux = NULL;
    PhyBidir *server_mux = NULL;
    if (window)
    {
        client_mux = phybidircreate(client_phy, 65536U);
        server_mux = phybidircreate(server_phy, window);
        client_phy = phybidirchannel(client_mux, 0);
        server_phy = phybidirchannel(server_mux, 0);
    }
    char *error = styxphyinit(&fixture.server, &ops, server_phy, 0777, 1, 2);
    pthread_t dispatcher;
    int good = !error && fixture.data && client_phy &&
        styxaddfile(&fixture.server, Qroot, DATA_NODE, "data", 0666, "fixture") &&
        !pthread_create(&dispatcher, NULL, serve, &fixture);
    if (good)
    {
        StyxClient *client = styxclientmountphy(client_phy, proposal, "fixture", "",
            delayed_close ? CLOSE_WAIT_MS : WAIT_MS, 8);
        good = exchange(client, unit, delayed_close);
        styxclientshutdown(client);
        styxclientfree(client);
        pthread_join(dispatcher, NULL);
        good = good && fixture.written == fixture.capacity &&
            (!delayed_close || fixture.closes == 1);
    }
    else
    {
        phyfree(client_phy);
        if (!error)
        {
            styxend(&fixture.server);
        }
    }
    phybidirfree(client_mux);
    phybidirfree(server_mux);
    free(fixture.data);
    printf("%s msize client=%u server=%u data=%zu transport=%s window=%zu%s\n",
        good ? "PASS" : "FAIL", proposal, ceiling, unit, window ? "P9MX/TCP" : "TCP", window,
        delayed_close ? " with delayed Tclunk" : "");
    return good;
}


/* EN: Verify both orders of asymmetric negotiation and the full negotiated
 * transfers up to the 16 MiB case. The largest client offer meets a 500-byte
 * server so the buffers allocated by both peers stay small.
 * RU: Проверить оба порядка согласования разных размеров и полные передачи
 * по согласованному пределу с примером на 16 МиБ. Наибольшее предложение
 * клиента встречает 500-байтовый предел сервера, поэтому буферы малы. */
int main(void)
{
    return run(MINIMUM_SIZE, MINIMUM_SIZE, 0, 0) && run(SMALL_SIZE, (unsigned)INT_MAX, 0, 0) &&
        run(SIZE_16_MIB, SMALL_SIZE, 0, 0) && run(SIZE_128_KIB, SIZE_128_KIB, 0, 0) &&
        run(SIZE_8_MIB, SIZE_8_MIB, 0, 0) && run(SIZE_8_MIB, SIZE_8_MIB, 65536U, 0) &&
        run(SIZE_16_MIB, SIZE_16_MIB, 0, 0) &&
        run(SIZE_16_MIB, SIZE_32_MIB, PHY_BIDIR_MAX_CAPACITY, 0) &&
        run(SMALL_SIZE, SMALL_SIZE, 65536U, 1) ? 0 : 1;
}
