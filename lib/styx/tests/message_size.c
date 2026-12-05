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
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define DATA_NODE 1U       /* Qid for the fixture's single byte stream. */
#define SMALL_SIZE 500U    /* Complete message ceiling for the constrained peer. */
#define TAIL_SIZE 31U      /* Short final transfer after the maximum-length request. */
#define WAIT_MS 10000U     /* One request deadline in this loopback fixture. */
#define CARRIER_CAPS (PHY_STREAM | PHY_ORDERED | PHY_RELIABLE) /* Ordered TCP stream. */

typedef struct Fixture
{
    Styxserver server; /* Owned by the dispatcher after starting the thread. */
    uchar *data;       /* Fixture's byte storage, allocated before serving. */
    size_t capacity;   /* Bytes available in data. */
    size_t written;    /* Contiguous confirmed prefix, set by the dispatcher. */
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


/* EN: Transfer one full negotiated batch and the short suffix in each direction.
 * RU: Передать полный согласованный блок и короткий остаток в каждом направлении. */
static int exchange(StyxClient *client, size_t unit)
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
    styxclientclunk(file);
    free(input);
    free(output);
    return good;
}


/* EN: Set the server's ceiling, mount with the client's proposal and compare both data directions.
 * RU: Задать предел сервера, смонтировать с предложением клиента и сверить данные в обе стороны. */
static int run(unsigned ceiling, unsigned proposal, int bidir)
{
    size_t unit = (ceiling < proposal ? ceiling : proposal) - IOHDRSZ;
    Fixture fixture = {.capacity = unit + TAIL_SIZE};
    Styxops ops = {.read = read_data, .write = write_data};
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
    if (bidir)
    {
        client_mux = phybidircreate(client_phy, 65536U);
        server_mux = phybidircreate(server_phy, 65536U);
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
        StyxClient *client = styxclientmountphy(client_phy, proposal, "fixture", "", WAIT_MS, 8);
        good = exchange(client, unit);
        styxclientshutdown(client);
        styxclientfree(client);
        pthread_join(dispatcher, NULL);
        good = good && fixture.written == fixture.capacity;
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
    printf("%s msize client=%u server=%u data=%zu transport=%s\n",
        good ? "PASS" : "FAIL", proposal, ceiling, unit, bidir ? "P9MX/TCP" : "TCP");
    return good;
}


/* EN: Verify either side can lower the ceiling, then send a full high-capacity frame.
 * RU: Проверить уменьшение предела обеими сторонами и полную крупную передачу. */
int main(void)
{
    return run(SMALL_SIZE, STYX_MAX_MSIZE, 0) && run(STYX_MAX_MSIZE, SMALL_SIZE, 0) &&
        run(STYX_MAX_MSIZE, STYX_MAX_MSIZE, 0) && run(STYX_MAX_MSIZE, STYX_MAX_MSIZE, 1) ? 0 : 1;
}
