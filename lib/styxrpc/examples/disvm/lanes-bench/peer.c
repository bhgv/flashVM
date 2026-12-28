/* Copyright (c) 2026 bhgv
 * EN: Echo ordered benchmark records on a mounted TCP session, with wire lane counters.
 * RU: Возвращать записи замера в смонтированной TCP-сессии и считать сетевые эпохи.
 */
#define _POSIX_C_SOURCE 200809L
#include "styxrpc/message_lanes.h"
#include "styxrpc/named_srecord.h"
#include "styxrpc/program.h"
#include "drivers/posix/fd.h"
#include "drivers/posix/tcp.h"
#include "mux/bidir.h"
#include "server.h"
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <openssl/crypto.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define DATA_A UINT32_C(65536) /* First independent data tag. / Первый независимый тег. */
#define DATA_B UINT32_C(65537) /* Second independent data tag. / Второй независимый тег. */
#define PROBE UINT32_C(65538)  /* Probe S-record uses ordered stream 1. / Тег замера в потоке 1. */
#define WINDOW_BYTES (2U * STYXRPC_MESSAGE_PAYLOAD_MAX) /* SDK queue bound in encoded bytes. / Бюджет SDK. */
#define ECHO_BYTES (4U * STYXRPC_MESSAGE_PAYLOAD_MAX)    /* Staged echo byte budget. / Буфер ответов. */
#define ECHO_RECORDS 1024U                              /* Staged echo record budget. / Число ответов. */

typedef struct Echo
{
    struct Echo *next; /* Following queued echo. / Следующий ответ. */
    size_t size;       /* Encoded length. / Длина. */
    uint32_t tag;      /* Application order stream. / Поток тега. */
    unsigned char bytes[]; /* Exactly the verified received frame. / Исходная проверенная запись. */
} Echo;

typedef struct Peer
{
    StyxRpcMessagePort *port;   /* Borrowed open named port. / Порт. */
    StyxRpcMessageLanes *lanes; /* Owned SDK controller. / Контроллер. */
    StyxPhyWake *wake;           /* Worker signal through close. / Пробуждение работника. */
    StyxRpcMessageType bulk;     /* Original TCP handler. / Исходный обработчик TCP. */
    Echo *head;                 /* Owned pending echoes. / Ожидающие ответы. */
    Echo **tail;                /* Append location. / Хвост. */
    size_t queued_bytes;        /* Encoded pending bytes. / Байты очереди. */
    size_t queued_records;      /* Pending records. / Записи очереди. */
    uint64_t data_records;      /* Validated incoming data. / Принятые записи данных. */
    uint64_t data_bytes;        /* Validated payload bytes before framing. / Байты тел данных. */
    uint64_t probes;            /* Validated probe requests. / Принятые замеры. */
    uint64_t echoed;            /* Replies admitted to the SDK. / Ответы, принятые SDK. */
    uint64_t rx_finish;         /* Incoming successful TLS endings. / Завершения входных TLS. */
    uint64_t tx_done;           /* Peer confirmations for outbound batches. / Подтверждения пакетов. */
    uint64_t aborts;            /* Observed remote aborts. / Удалённые отмены. */
    int opened;                 /* This process uses its key once. / Одно открытие. */
    int failed;                 /* Terminal validation or scheduling failure. / Признак ошибки. */
} Peer;


/* EN: Read one fresh inherited regular key descriptor and consume it.
 * RU: Прочитать и закрыть унаследованный обычный дескриптор нового ключа. */
static int key_read(const char *text, unsigned char *key)
{
    char *end;
    errno = 0;
    long number = strtol(text, &end, 10);
    if (errno || !*text || *end || number < 3 || number > INT_MAX)
    {
        return 0;
    }
    int fd = (int)number;
    struct stat status;
    size_t used = 0;
    if (!fstat(fd, &status) && S_ISREG(status.st_mode) && status.st_size == STYXRPC_BULK_TCP_KEY_BYTES)
    {
        while (used < STYXRPC_BULK_TCP_KEY_BYTES)
        {
            ssize_t n = pread(fd, key + used, STYXRPC_BULK_TCP_KEY_BYTES - used, (off_t)used);
            if (n < 0 && errno == EINTR)
            {
                continue;
            }
            if (n <= 0)
            {
                break;
            }
            used += (size_t)n;
        }
    }
    close(fd);
    return used == STYXRPC_BULK_TCP_KEY_BYTES;
}


/* EN: Capture the sole port while the test provider owns the server.
 * RU: Заимствовать единственный порт на время владения сервером. */
static void opened(StyxRpcMessagePort *port, void *context)
{
    Peer *peer = context;
    peer->failed |= peer->opened;
    peer->opened = 1;
    peer->port = port;
}


/* EN: Retire the borrowed port when its client closes it.
 * RU: Снять заимствование порта при закрытии клиентом. */
static void closed(StyxRpcMessagePort *port, void *context)
{
    Peer *peer = context;
    if (peer->port == port)
    {
        peer->port = NULL;
    }
}


/* EN: Signal the owner from a worker while the server wake pin is retained.
 * RU: Подать сигнал владельцу из работника, пока закреплена цель пробуждения. */
static void wake_owner(void *context)
{
    Peer *peer = context;
    if (peer->wake)
    {
        styxphywake(peer->wake);
    }
}


/* EN: Copy one accepted valid frame for echo. Enforce the benchmark's bounded queue.
 * RU: Скопировать проверенную запись для ответа с контролем бюджета очереди. */
static int receive(void *context, uint32_t tag, uint64_t ordinal, const void *bytes, size_t size)
{
    Peer *peer = context;
    FVM_SUnified wire;
    (void)ordinal;
    if (!styxrpc_named_srecord_read(bytes, size, &wire) ||
        ((tag != DATA_A && tag != DATA_B) ? tag != 1 || wire.tag != PROBE : wire.tag != tag) ||
        size > ECHO_BYTES - peer->queued_bytes || peer->queued_records >= ECHO_RECORDS)
    {
        peer->failed = 1;
        return 0;
    }
    Echo *echo = malloc(sizeof(*echo) + size);
    if (!echo)
    {
        peer->failed = 1;
        return 0;
    }
    *echo = (Echo){.size = size, .tag = tag};
    memcpy(echo->bytes, bytes, size);
    *peer->tail = echo;
    peer->tail = &echo->next;
    peer->queued_bytes += size;
    ++peer->queued_records;
    if (tag == 1)
    {
        ++peer->probes;
    }
    else
    {
        ++peer->data_records;
        peer->data_bytes += wire.body_size;
    }
    return 1;
}


/* EN: Count batch completions and aborts in the actual TCP control messages.
 * RU: Учесть завершения и отмены пакетов из фактических управляющих сообщений TCP. */
static int observe(StyxRpcMessagePort *port, void *context, const void *bytes, size_t size)
{
    Peer *peer = context;
    StyxRpcBulkRecord record;
    if (!styxrpc_bulk_control_read(bytes, size, &record))
    {
        peer->failed = 1;
        return 0;
    }
    int good = peer->bulk.recv(port, peer->bulk.context, bytes, size);
    peer->rx_finish += good && record.action == STYXRPC_BULK_FINISH;
    peer->tx_done += good && record.action == STYXRPC_BULK_DONE;
    peer->aborts += good && record.action == STYXRPC_BULK_ABORT;
    peer->failed |= !good;
    return good;
}


/* EN: Drop one accepted echo or dispose it during teardown.
 * RU: Удалить принятый ответ либо освободить его при завершении. */
static void pop(Peer *peer)
{
    Echo *echo = peer->head;
    peer->head = echo->next;
    if (!peer->head)
    {
        peer->tail = &peer->head;
    }
    peer->queued_bytes -= echo->size;
    --peer->queued_records;
    free(echo);
}


/* EN: Fill the SDK queue once per owner turn, then schedule both paths.
 * RU: Заполнить очередь SDK за один такт и обслужить оба пути. */
static int drive(Peer *peer, int *progress)
{
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time))
    {
        return 0;
    }
    uint64_t now = (uint64_t)time.tv_sec * 1000U + (uint64_t)time.tv_nsec / 1000000U;
    while (peer->head)
    {
        Echo *echo = peer->head;
        StyxRpcStatus queued = styxrpc_message_lanes_send(peer->lanes, echo->tag, echo->bytes, echo->size, now);
        if (queued == STYXRPC_MORE)
        {
            break;
        }
        if (queued != STYXRPC_OK)
        {
            return 0;
        }
        ++peer->echoed;
        *progress = 1;
        pop(peer);
    }
    StyxRpcStatus step = styxrpc_message_lanes_step(peer->lanes, peer->port, now);
    *progress |= step == STYXRPC_OK;
    return step != STYXRPC_INVALID;
}


/* EN: Publish the same schema for the base and adaptive profiles.
 * RU: Опубликовать одну схему для базового и адаптивного режимов. */
static int publish(Peer *peer, StyxRpcServer *server)
{
    StyxRpcMessageType types[3];
    if (!styxrpc_message_lanes_types(peer->lanes, types, 18, 19) ||
        !styxrpc_message_lanes_parallel(peer->lanes, 2, STYXRPC_MESSAGE_PAYLOAD_MAX, 20, &types[2]))
    {
        return 0;
    }
    peer->bulk = types[1];
    types[1].recv = observe;
    types[1].context = peer;
    const StyxRpcMessageSpec spec = {types, 3, opened, closed, peer};
    return styxrpc_messages_publish(server, ".rpc-lanes", &spec) == STYXRPC_OK;
}


/* EN: Consume the accepted carrier and serve until its mounted client retires.
 * RU: Обслуживать принятое соединение до завершения смонтированного клиента. */
static int serve(Peer *peer, int fd)
{
    PhyBidir *mux = phybidircreate(phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE), PHY_BIDIR_MAX_CAPACITY);
    StyxRpcRegistration nodes[4];
    StyxRpcPrograms programs;
    StyxRpcServer *server = mux && styxrpc_programs_init(&programs, nodes, 4) ?
        styxrpc_program_server_create(phybidirchannel(mux, 0), &programs) : NULL;
    int good = server && publish(peer, server);
    int progress = 0;
    if (good)
    {
        peer->wake = styxrpc_server_pin_wake(server);
    }
    while (good && styxrpc_server_step_for(server, progress ? 0 : 5))
    {
        progress = 0;
        good = !peer->failed && (!peer->port || drive(peer, &progress));
    }
    styxrpc_server_destroy(server);
    styxrpc_message_lanes_close(peer->lanes);
    peer->lanes = NULL;
    styxphywakefree(peer->wake);
    phybidirfree(mux);
    good = good && !peer->failed && !peer->head && peer->data_records && peer->probes &&
        peer->echoed == peer->data_records + peer->probes;
    while (peer->head)
    {
        pop(peer);
    }
    printf("PEER %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 "\n",
        peer->data_records, peer->data_bytes, peer->probes, peer->rx_finish, peer->tx_done, peer->aborts);
    return good;
}


/* EN: Bind the authorized endpoint and measure one fresh paired TCP connection.
 * RU: Открыть заданный слушатель и измерить одну новую парную TCP-сессию. */
int main(int argc, char **argv)
{
    unsigned char key[STYXRPC_BULK_TCP_KEY_BYTES] = {0};
    if (argc != 6 || (strcmp(argv[5], "base") && strcmp(argv[5], "adaptive")) || !key_read(argv[4], key))
    {
        OPENSSL_cleanse(key, sizeof(key));
        fputs("usage: styxrpc-lanes-bench-peer LOCAL PEER PORT KEY_FD base|adaptive\n", stderr);
        return 2;
    }
    int adaptive = !strcmp(argv[5], "adaptive");
    Peer peer = {0};
    peer.tail = &peer.head;
    const uint32_t tags[] = {1, DATA_A, DATA_B};
    const StyxRpcMessageLanesConfig config = {.listen_address = argv[1], .peer_address = argv[2],
        .session_key = key, .side = 1, .tags = tags, .tag_count = 3, .queue_bytes = WINDOW_BYTES,
        .batch_bytes = STYXRPC_MESSAGE_PAYLOAD_MAX, .batch_records = 32, .reorder_window = 32,
        .high_records = adaptive ? 8 : 0, .high_age_ms = adaptive ? 20 : 0, .high_rtt_ms = adaptive ? 30 : 0,
        .probe_interval_ms = 250, .io_buffer_bytes = STYXRPC_MESSAGE_PAYLOAD_MAX,
        .idle_ms = 3000, .retry_ms = 500, .recv = receive, .notify = wake_owner, .state = &peer};
    peer.lanes = styxrpc_message_lanes_create(&config);
    OPENSSL_cleanse(key, sizeof(key));
    unsigned port;
    int listener = peer.lanes ? phytcplisten(argv[1], argv[3], &port) : -1;
    if (listener < 0)
    {
        styxrpc_message_lanes_close(peer.lanes);
        fputs("cannot initialize benchmark listener\n", stderr);
        return 1;
    }
    int fd = -1;
    if (printf("READY %u\n", port) >= 0 && !fflush(stdout))
    {
        fd = phytcpaccept(listener);
    }
    close(listener);
    if (fd < 0)
    {
        styxrpc_message_lanes_close(peer.lanes);
        return 1;
    }
    return serve(&peer, fd) ? 0 : 1;
}
