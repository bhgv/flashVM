/* Copyright (c) 2026 bhgv
 * EN: Drive an independent SDK peer for the mounted DisVM adaptive exchange test.
 * RU: Независимый SDK-узел для теста адаптивного обмена смонтированного DisVM.
 */
#define _POSIX_C_SOURCE 200809L
#include "styxrpc/message_lanes.h"
#include "styxrpc/named_srecord.h"
#include "styxrpc/program.h"
#include "drivers/posix/fd.h"
#include "mux/bidir.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define COUNT 64U       /* Records per test tag. / Записей на тег. */
#define SIZE 279U       /* Payload bytes in each record. / Размер тела. */
#define FIRST 65536U    /* First independent application tag. / Первый независимый тег. */

typedef struct Peer
{
    StyxRpcMessagePort *port;     /* Borrowed named message port. / Порт обмена. */
    StyxRpcMessageLanes *lanes;  /* Owned server controller. / Контроллер. */
    StyxRpcMessageType bulk;     /* Original TCP receiver. / Исходный TCP обработчик. */
    StyxRpcMessageType profile;  /* Original lane control receiver. / Управление каналами. */
    unsigned received[2];       /* Next sequence for each incoming tag. / Следующий номер. */
    unsigned sent;               /* Next outbound record in alternation. / Следующая отправка. */
    unsigned from_dis;           /* DisVM-originated TCP offers. / TCP предложения DisVM. */
    unsigned to_dis;             /* Confirmed SDK-originated TCP batches. / Пакеты SDK. */
    unsigned aborted;            /* Observed TCP failures. / Сбои TCP. */
    unsigned accepts;            /* Accepted SDK-originated TCP offers. / Принятые пакеты SDK. */
    int delayed_probe;           /* Initial probe already delayed. / Первый замер задержан. */
} Peer;


/* EN: Return one reproducible byte of the fixture, preserving a tag marker at the end.
 * RU: Вернуть воспроизводимый байт с маркером тега в конце тела. */
static unsigned char pattern(unsigned stream, unsigned seq, unsigned offset)
{
    return (unsigned char)(offset == SIZE - 1 ? stream + 65 : seq * 7U + offset + stream * 19U);
}


/* EN: Verify exact S-record bytes, tag and order across both base and TCP delivery.
 * RU: Проверить точную S-запись, тег и порядок на основном и TCP каналах. */
static int receive(void *context, uint32_t tag, uint64_t ordinal, const void *bytes, size_t size)
{
    Peer *peer = context;
    FVM_SUnified record;
    if (tag < FIRST || tag > FIRST + 1U || !styxrpc_named_srecord_read(bytes, size, &record) ||
        record.tag != tag || record.body_size != SIZE)
    {
        return 0;
    }
    unsigned stream = tag - FIRST;
    unsigned seq = peer->received[stream];
    if (ordinal != seq || seq >= COUNT)
    {
        return 0;
    }
    for (unsigned i = 0; i < SIZE; ++i)
    {
        if (record.body[i] != pattern(stream, seq, i))
        {
            return 0;
        }
    }
    ++peer->received[stream];
    return 1;
}


/* EN: Observe real dedicated-transport records before passing them to the SDK.
 * RU: Учесть записи отдельного транспорта перед передачей SDK. */
static int observe(StyxRpcMessagePort *port, void *context, const void *bytes, size_t size)
{
    Peer *peer = context;
    StyxRpcBulkRecord record;
    if (!styxrpc_bulk_control_read(bytes, size, &record))
    {
        return 0;
    }
    peer->from_dis += record.action == STYXRPC_BULK_OFFER;
    peer->to_dis += record.action == STYXRPC_BULK_DONE;
    peer->aborted += record.action == STYXRPC_BULK_ABORT;
    peer->accepts += record.action == STYXRPC_BULK_ACCEPT;
    return peer->bulk.recv(port, peer->bulk.context, bytes, size);
}


/* EN: Delay the first real base RTT probe to make the sender pressure deterministic.
 * RU: Задержать первый действительный замер RTT основного порта для воспроизводимого порога. */
static int observe_profile(StyxRpcMessagePort *port, void *context, const void *input, size_t size)
{
    Peer *peer = context;
    const unsigned char *bytes = input;
    if (!peer->delayed_probe && size == 13 && bytes[0] == 6)
    {
        const struct timespec pause = {0, 75000000L};
        peer->delayed_probe = 1;
        nanosleep(&pause, NULL);
    }
    return peer->profile.recv(port, peer->profile.context, input, size);
}


/* EN: Retain the single test port until its server-owned close hook.
 * RU: Заимствовать единственный порт до колбэка закрытия сервера. */
static void opened(StyxRpcMessagePort *port, void *context)
{
    Peer *peer = context;
    peer->port = port;
}


/* EN: Clear the borrowed port when the guest clunks it.
 * RU: Снять заимствование порта при закрытии гостем. */
static void closed(StyxRpcMessagePort *port, void *context)
{
    Peer *peer = context;
    if (peer->port == port)
    {
        peer->port = NULL;
    }
}


/* EN: Return a validated inherited descriptor argument or -1.
 * RU: Вернуть проверенный номер унаследованного дескриптора либо -1. */
static int descriptor(const char *text)
{
    char *end;
    long value = strtol(text, &end, 10);
    return *text && !*end && value >= 3 && value <= INT_MAX ? (int)value : -1;
}


/* EN: Queue an interleaved reply burst after both incoming streams have been verified.
 * RU: Поставить чередующийся пакет ответов после проверки двух входящих потоков. */
static int move(Peer *peer)
{
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time))
    {
        return 0;
    }
    uint64_t now = (uint64_t)time.tv_sec * 1000U + (uint64_t)time.tv_nsec / 1000000U;
    while (peer->received[0] == COUNT && peer->received[1] == COUNT && peer->sent < 2 * COUNT)
    {
        unsigned stream = peer->sent % 2, seq = peer->sent / 2;
        unsigned char bytes[SIZE], wire[SIZE + FVM_SUNIFIED_OVERHEAD];
        for (unsigned i = 0; i < SIZE; ++i)
        {
            bytes[i] = pattern(stream, seq, i);
        }
        size_t used;
        if (fvm_sunified_write(FIRST + stream, bytes, SIZE, wire, sizeof(wire), &used) != FVM_S_OK)
        {
            return 0;
        }
        StyxRpcStatus queued = styxrpc_message_lanes_send(peer->lanes, FIRST + stream, wire, used, now);
        if (queued == STYXRPC_MORE)
        {
            break;
        }
        if (queued != STYXRPC_OK)
        {
            return 0;
        }
        ++peer->sent;
    }
    return styxrpc_message_lanes_step(peer->lanes, peer->port, now) != STYXRPC_INVALID;
}


/* EN: Serve the independent loopback endpoint on the inherited Styx carrier.
 * RU: Обслужить независимый конец loopback на унаследованном транспорте Styx. */
int main(int argc, char **argv)
{
    int fd = argc == 4 ? descriptor(argv[1]) : -1;
    int key_fd = argc == 4 ? descriptor(argv[2]) : -1;
    unsigned char key[STYXRPC_BULK_TCP_KEY_BYTES];
    if (fd < 0 || key_fd < 0 || pread(key_fd, key, sizeof(key), 0) != (ssize_t)sizeof(key))
    {
        return 2;
    }
    close(key_fd);
    int failure = !strcmp(argv[3], "fallback");
    if (failure)
    {
        key[0] ^= 0x80;
    }
    Peer peer = {0};
    const uint32_t tags[] = {1, FIRST, FIRST + 1U};
    const StyxRpcMessageLanesConfig config = {.listen_address = "127.0.0.1", .peer_address = "127.0.0.1",
        .session_key = key, .side = 1, .tags = tags, .tag_count = 3, .queue_bytes = 32768,
        .batch_bytes = STYXRPC_MESSAGE_PAYLOAD_MAX, .batch_records = 32, .reorder_window = 32, .high_records = 8,
        .io_buffer_bytes = 4096, .idle_ms = 2000, .retry_ms = 5000, .recv = receive, .state = &peer};
    peer.lanes = styxrpc_message_lanes_create(&config);
    memset(key, 0, sizeof(key));
    PhyBidir *mux = phybidircreate(phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE), 65536U);
    StyxRpcRegistration nodes[4];
    StyxRpcPrograms programs;
    StyxRpcServer *server = mux && styxrpc_programs_init(&programs, nodes, 4) ?
        styxrpc_program_server_create(phybidirchannel(mux, 0), &programs) : NULL;
    StyxRpcMessageType types[3];
    StyxRpcMessageSpec spec = {types, 3, opened, closed, &peer};
    int good = server && peer.lanes && styxrpc_message_lanes_types(peer.lanes, types, 18, 19) &&
        styxrpc_message_lanes_parallel(peer.lanes, 2, 2U * STYXRPC_MESSAGE_PAYLOAD_MAX, 20, &types[2]);
    if (good)
    {
        peer.profile = types[0];
        types[0].recv = observe_profile;
        types[0].context = &peer;
        peer.bulk = types[1];
        types[1].recv = observe;
        types[1].context = &peer;
        good = styxrpc_messages_publish(server, ".rpc-lanes", &spec) == STYXRPC_OK;
    }
    while (good && styxrpc_server_step_for(server, 10))
    {
        good = !peer.port || move(&peer);
    }
    styxrpc_server_destroy(server);
    styxrpc_message_lanes_close(peer.lanes);
    phybidirfree(mux);
    good = good && peer.sent == 2 * COUNT && peer.received[0] == COUNT && peer.received[1] == COUNT &&
        peer.delayed_probe && peer.from_dis && (failure ? peer.accepts && !peer.to_dis : peer.to_dis && !peer.aborted);
    printf("%s mounted lanes: %u/%u received, %u sent, %u DisVM offers, %u SDK done, %u SDK accepts, %u aborts\n",
        good ? "PASS" : "FAIL", peer.received[0], peer.received[1], peer.sent,
        peer.from_dis, peer.to_dis, peer.accepts, peer.aborted);
    return good ? 0 : 1;
}
