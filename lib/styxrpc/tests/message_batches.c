/* Copyright (c) 2026 bhgv
 * EN: Check UniBus FIFO bytes and actual Styx request sizes over an independent SDK session.
 * RU: Проверить порядок байтов UniBus и фактические размеры запросов Styx в отдельной сессии SDK.
 */
#include <lib9.h>
#include <styx.h>
#include "client.h"
#include "drivers/posix/fd.h"
#include "styxrpc/messages.h"
#include "styxrpc/program.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#define TEST_MSIZE 16384U /* Full Styx message budget including the header. */
#define TEST_IOUNIT 7000U /* Optional tighter server-imposed limit for the message fid. */
#define RECORDS 8U       /* A burst large enough to fill several requests. */
#define BODY_SIZE 3000U  /* Ordinary record body, before wire headers. */
#define SMALL_SIZE 9U    /* Single record body, sent by a separate flush. */
#define TEST_TAG 7U      /* The fixture's outgoing tag for app.batch. */

typedef struct Trace
{
    unsigned iounit;        /* Optional overridden Ropen limit for this test session. */
    unsigned read_count;    /* All outgoing Tread requests. */
    unsigned first_reply;   /* First nonempty server reply's data bytes. */
    unsigned writes[8];     /* Outgoing Twrite sizes including the binding declaration. */
    unsigned write_count;   /* Number of captured Twrite requests. */
    int bad_size;           /* A read ignored the agreed payload limit or trace slots ran out. */
} Trace;

typedef struct Sink
{
    unsigned records; /* Application records accepted on this owner. */
    int done;         /* Client observed the acknowledgement record. */
    int error;        /* Server could not queue its initial records. */
} Sink;

static pthread_mutex_t trace_lock = PTHREAD_MUTEX_INITIALIZER; /* Serializes encoder trace counters. */
static Trace trace; /* Selected once per pair, inspected after the transport owners retire. */

uint __real_convS2M(Fcall *call, uchar *bytes, uint capacity);


/* EN: Trace payload counts at the wire encoder. Return its actual encoded size.
 * Override a borrowed Ropen by copy when testing a smaller fid limit.
 * RU: Учесть размеры данных при кодировании, вернуть длину от штатного кодека.
 * Для испытания меньшего лимита скорректировать копию заимствованного Ropen. */
uint __wrap_convS2M(Fcall *call, uchar *bytes, uint capacity)
{
    Fcall frame = *call;
    pthread_mutex_lock(&trace_lock);
    if (frame.type == Ropen && trace.iounit)
    {
        frame.iounit = trace.iounit;
    }
    if (frame.type == Tread)
    {
        unsigned unit = trace.iounit ? trace.iounit : TEST_MSIZE - IOHDRSZ;
        ++trace.read_count;
        trace.bad_size |= frame.count != unit;
    }
    if (frame.type == Rread && !trace.first_reply)
    {
        trace.first_reply = frame.count;
    }
    if (frame.type == Twrite)
    {
        if (trace.write_count < sizeof(trace.writes) / sizeof(*trace.writes))
        {
            trace.writes[trace.write_count++] = frame.count;
        }
        else
        {
            trace.bad_size = 1;
        }
    }
    pthread_mutex_unlock(&trace_lock);
    return __real_convS2M(&frame, bytes, capacity);
}


/* EN: Check size bytes of the borrowed body against its expected ordinal byte.
 * RU: Сверить size заимствованных байтов с ожидаемым байтом порядкового номера. */
static int matches(const void *payload, size_t size, unsigned ordinal)
{
    const unsigned char *bytes = payload;
    for (size_t i = 0; i < size; ++i)
    {
        if (bytes[i] != ordinal)
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Enqueue size deterministic bytes for ordinal on the borrowed port.
 * RU: Поставить size проверяемых байтов номера ordinal в очередь порта. */
static int send_body(StyxRpcMessagePort *port, size_t size, unsigned ordinal)
{
    unsigned char body[BODY_SIZE];
    memset(body, ordinal, size);
    return styxrpc_message_send(port, "app.batch", 1, body, size) == STYXRPC_OK;
}


/* EN: Validate the client's single record and ordered burst, then acknowledge the last record.
 * RU: Проверить одиночную запись и порядок серии клиента, подтвердить последнюю запись. */
static int recv_server(StyxRpcMessagePort *port, void *context, const void *payload, size_t size)
{
    Sink *sink = context;
    size_t expected = sink->records ? BODY_SIZE : SMALL_SIZE;
    if (size != expected || !matches(payload, size, sink->records))
    {
        return 0;
    }
    ++sink->records;
    return sink->records != RECORDS + 1U || send_body(port, 0, 0);
}


/* EN: Validate both initial records or the final empty acknowledgement; context is client-owned.
 * RU: Проверить две первые записи или последнее пустое подтверждение в состоянии клиента. */
static int recv_client(StyxRpcMessagePort *port, void *context, const void *payload, size_t size)
{
    (void)port;
    Sink *sink = context;
    if (sink->records == 2 && !size && !sink->done)
    {
        sink->done = 1;
        return 1;
    }
    if (sink->records >= 2 || size != BODY_SIZE || !matches(payload, size, sink->records))
    {
        return 0;
    }
    ++sink->records;
    return 1;
}


/* EN: Queue 6,000 body bytes before the client's first receive on the opened port.
 * RU: Поставить в очередь 6 000 байтов данных до первого чтения клиента. */
static void opened_port(StyxRpcMessagePort *port, void *context)
{
    Sink *sink = context;
    sink->error = !send_body(port, BODY_SIZE, 0) || !send_body(port, BODY_SIZE, 1);
}


/* EN: Serve the adopted server until the client disconnects, then destroy it.
 * RU: Обслуживать переданный сервер до отключения клиента, затем освободить его. */
static void *serve_port(void *context)
{
    StyxRpcServer *server = context;
    while (styxrpc_server_step(server))
    {
    }
    styxrpc_server_destroy(server);
    return NULL;
}


/* EN: Evented workers may publish before the test's next pump; no callback dispatch here.
 * RU: Потоки могут подготовить данные до следующего pump. Колбэки здесь не вызываются. */
static void notify_owner(void *context)
{
    (void)context;
}


/* EN: Run step on the port owner until the evented slot is ready or the test deadline expires.
 * RU: Выполнять step у владельца порта до готовности событийного слота или истечения срока. */
static int progress(StyxRpcMessagePort *port, StyxRpcStatus (*step)(StyxRpcMessagePort *), int evented)
{
    const struct timespec delay = {0, 1000000};
    unsigned attempts = evented ? 5000U : 1U;
    for (unsigned i = 0; i < attempts; ++i)
    {
        StyxRpcStatus status = step(port);
        if (status != STYXRPC_MORE)
        {
            return status == STYXRPC_OK;
        }
        nanosleep(&delay, NULL);
    }
    return 0;
}


/* EN: Use both sizes on one owned fid. The caller keeps client alive through close.
 * RU: Передать оба размера через один fid. Вызывающий удерживает client до close. */
static int exchange(StyxClient *client, int evented)
{
    Sink sink = {0};
    StyxRpcMessageType type = {"app.batch", 1, TEST_TAG, recv_client, &sink};
    StyxRpcMessageSpec spec = {.types = &type, .count = 1};
    StyxRpcMessagePort *port = NULL;
    int good = styxrpc_messages_open_at(client, NULL, &spec, &port) == STYXRPC_OK &&
        styxrpc_messages_flush(port) == STYXRPC_OK &&
        (!evented || styxrpc_messages_evented(port, notify_owner, NULL) == STYXRPC_OK) &&
        progress(port, styxrpc_messages_pump, evented) && sink.records == 2 &&
        send_body(port, SMALL_SIZE, 0) && progress(port, styxrpc_messages_flush, evented);
    for (unsigned i = 1; good && i <= RECORDS; ++i)
    {
        good = send_body(port, BODY_SIZE, i);
    }
    good = good && progress(port, styxrpc_messages_flush, evented) &&
        progress(port, styxrpc_messages_pump, evented) && sink.done;
    styxrpc_messages_close(port);
    return good;
}


/* EN: After both wire owners retire, compare one short write and every burst chunk.
 * RU: После завершения потоков сверить одиночную запись и все порции серии. */
static int check_trace(unsigned unit, int evented)
{
    unsigned char body[BODY_SIZE] = {0};
    unsigned char wire[BODY_SIZE + 32U];
    size_t small, record;
    if (trace.bad_size || trace.read_count < 2 || (!evented && trace.read_count != 2) ||
        trace.first_reply <= 2U * BODY_SIZE ||
        trace.first_reply >= unit || trace.write_count < 4 ||
        fvm_srecord_write(TEST_TAG, body, SMALL_SIZE, wire, sizeof(wire), &small) != FVM_S_OK ||
        fvm_srecord_write(TEST_TAG, body, BODY_SIZE, wire, sizeof(wire), &record) != FVM_S_OK ||
        trace.writes[1] != small)
    {
        return 0;
    }
    unsigned request = 2;
    size_t left = RECORDS * record;
    while (left)
    {
        size_t bytes = left < unit ? left : unit;
        if (request == trace.write_count || trace.writes[request++] != bytes)
        {
            return 0;
        }
        left -= bytes;
    }
    return request == trace.write_count;
}


/* EN: Mount a fresh Unix socket pair, publish .unibus and exercise the selected pump mode.
 * RU: Смонтировать новую пару Unix-сокетов, опубликовать .unibus и проверить выбранный режим. */
static int run(unsigned iounit, int evented)
{
    trace = (Trace){.iounit = iounit};
    Sink sink = {0};
    StyxRpcMessageType type = {"app.batch", 1, TEST_TAG, recv_server, &sink};
    StyxRpcMessageSpec spec = {.types = &type, .count = 1, .opened = opened_port, .context = &sink};
    StyxRpcRegistration nodes[4];
    StyxRpcPrograms programs;
    int sockets[2];
    if (!styxrpc_programs_init(&programs, nodes, sizeof(nodes) / sizeof(*nodes)) ||
        socketpair(AF_UNIX, SOCK_STREAM, 0, sockets))
    {
        return 0;
    }
    StyxRpcServer *server = styxrpc_program_server_create(
        phyposixfd(sockets[1], PHY_STREAM | PHY_ORDERED | PHY_RELIABLE), &programs);
    pthread_t owner;
    if (!server || styxrpc_messages_publish(server, NULL, &spec) != STYXRPC_OK ||
        pthread_create(&owner, NULL, serve_port, server))
    {
        styxrpc_server_destroy(server);
        close(sockets[0]);
        return 0;
    }
    StyxClient *client = styxclientmountfd(sockets[0], TEST_MSIZE, "batch-test", "", 1000, 8);
    int good = client && exchange(client, evented);
    styxclientshutdown(client);
    styxclientfree(client);
    pthread_join(owner, NULL);
    unsigned unit = iounit ? iounit : TEST_MSIZE - IOHDRSZ;
    if (!good || sink.error || sink.records != RECORDS + 1U || !check_trace(unit, evented))
    {
        fprintf(stderr, "UniBus batch failed (evented=%d, iounit=%u, I/O=%d, records=%u, writes=%u, reads=%u, first reply=%u)\n",
            evented, unit, good, sink.records, trace.write_count, trace.read_count, trace.first_reply);
        return 0;
    }
    return 1;
}


/* EN: Check both pump modes with the connection limit and a smaller fid limit.
 * RU: Проверить оба режима обмена с лимитом соединения и меньшим лимитом fid. */
int main(void)
{
    return run(0, 0) && run(TEST_IOUNIT, 0) && run(0, 1) && run(TEST_IOUNIT, 1) ? 0 : 1;
}
