/* Copyright (c) 2026 bhgv
 * EN: Drive two local bulk streams and cancellation over a real UniBus session.
 * RU: Проверить два локальных потока данных и отмену в настоящей сессии UniBus.
 */
#include "styxrpc/bulk_fifo.h"
#include "styxrpc/messages.h"
#include "styxrpc/scalar_client.h"
#include "styxrpc/scalar_module.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

#define COUNT 4                  /* Independent offers on one session. / Обмены одной сессии. */
#define CHUNK 65536              /* Test buffer bytes. / Байты тестового буфера. */
#define LARGE (3U * 1024U * 1024U + 17U) /* Verified bytes per large stream. / Размер каждого потока. */
#define CAPS (PHY_STREAM | PHY_ORDERED | PHY_RELIABLE) /* Ordered control stream. / Поток управления. */
#define FIRST_ID 30U             /* First fixture identity. / Первый ID теста. */
#define HUGE UINT64_C(200000000000) /* Accepted then cancelled. / Заявлено перед отменой. */

typedef struct Transfer
{
    StyxRpcBulkFifo *client_end;   /* Owned client endpoint. / Конец клиента. */
    StyxRpcBulkFifo *server_end;   /* Owned server endpoint. / Конец сервера. */
    StyxRpcBulkFifo *sender;       /* Alias for the producer. / Ссылка на отправителя. */
    StyxRpcBulkFifo *receiver;     /* Alias for the consumer. / Ссылка на приёмник. */
    uint64_t length;              /* Exact count. / Точная длина. */
    uint64_t sent;                /* Confirmed FIFO writes. / Записано в FIFO. */
    uint64_t received;            /* Confirmed FIFO reads. / Прочитано из FIFO. */
} Transfer;

typedef struct Fixture
{
    StyxRpcServer *server;        /* Owned by the dispatch thread. / Владелец — поток обслуживания. */
    StyxRpcMessagePort *server_port; /* Used by the provider thread. / Порт потока сервера. */
    StyxRpcMessagePort *client_port; /* Used by the caller thread. / Порт потока клиента. */
    Transfer transfers[COUNT];   /* Prepared before dispatch. / Создаётся до запуска сервера. */
} Fixture;

typedef struct Control
{
    Fixture *fixture; /* Borrowed through port close. / Заимствуется до закрытия порта. */
    int server;       /* The provider end if nonzero. / Неноль у сервера. */
} Control;


/* EN: Return one byte at offset. Patterns span many ring wraps.
 * RU: Вернуть байт по смещению. Последовательность проверяет обороты буфера. */
static unsigned char pattern(uint64_t offset)
{
    return (unsigned char)(offset ^ (offset >> 9) ^ (offset >> 18));
}


/* EN: Capture the opened port for this provider-side control context.
 * RU: Запомнить открытый порт в контексте управления сервера. */
static void opened(StyxRpcMessagePort *port, void *opaque)
{
    Control *control = opaque;
    control->fixture->server_port = port;
}


/* EN: Demultiplex the shared UniBus port by the exact transfer identity.
 * RU: Направить запись общего порта UniBus по точному ID передачи. */
static int recv_control(StyxRpcMessagePort *port, void *opaque, const void *payload, size_t size)
{
    Control *control = opaque;
    StyxRpcBulkRecord record;
    if (!styxrpc_bulk_control_read(payload, size, &record) ||
        record.id < FIRST_ID || record.id - FIRST_ID >= COUNT)
    {
        return 0;
    }
    Transfer *item = &control->fixture->transfers[record.id - FIRST_ID];
    StyxRpcBulkFifo *end = control->server ? item->server_end : item->client_end;
    return styxrpc_bulk_fifo_control_recv(port, end, payload, size);
}


/* EN: Drive one server-side transfer or answer the independent scalar probe.
 * RU: Обслужить один поток на сервере либо ответить независимому скалярному вызову. */
static int tick(void *opaque, int64_t argument, int64_t *result)
{
    Fixture *fixture = opaque;
    if (argument < 0 || argument >= COUNT)
    {
        *result = argument + 1;
    }
    else
    {
        Transfer *item = &fixture->transfers[argument];
        *result = styxrpc_bulk_fifo_step(item->server_end, fixture->server_port);
    }
    return 1;
}


/* EN: Dispatch the real 9P server until the mounted peer disconnects.
 * RU: Обслуживать настоящий сервер 9P до отключения клиента. */
static void *dispatch(void *opaque)
{
    Fixture *fixture = opaque;
    while (styxrpc_server_step(fixture->server))
    {
    }
    styxrpc_server_destroy(fixture->server);
    return NULL;
}


/* EN: Publish one UniBus object shared by all prepared provider endpoints.
 * RU: Опубликовать общий объект UniBus для всех подготовленных концов сервера. */
static int publish(Fixture *fixture, Control *control)
{
    StyxRpcMessageType type = {STYXRPC_BULK_CONTROL_TYPE, STYXRPC_BULK_CONTROL_VERSION,
        11, recv_control, control};
    StyxRpcMessageSpec spec = {&type, 1, opened, NULL, control};
    return styxrpc_messages_publish(fixture->server, "bulk", &spec) == STYXRPC_OK;
}


/* EN: Open the client's control object and register its local receiver callback.
 * RU: Открыть управляющий объект клиента и зарегистрировать местный колбэк. */
static int open_control(StyxClient *client, Control *control)
{
    StyxRpcMessageType type = {STYXRPC_BULK_CONTROL_TYPE, STYXRPC_BULK_CONTROL_VERSION,
        7, recv_control, control};
    StyxRpcMessageSpec spec = {&type, 1, NULL, NULL, NULL};
    return styxrpc_messages_open_at(client, "bulk", &spec, &control->fixture->client_port) == STYXRPC_OK;
}


/* EN: Use a regular named call independently of the payload FIFOs.
 * RU: Выполнить штатный именованный вызов независимо от потоков данных. */
static int invoke(StyxClient *client, int64_t argument, int64_t *result)
{
    return styxrpc_scalar_invoke(client, "mounted/bulk.dis", "tick", STYXRPC_INT_SIGNATURE,
        argument, 1000, result) == STYXRPC_CALL_OK;
}


/* EN: Step both control owners and deliver queued records on the shared session.
 * RU: Обслужить оба конца управления и доставить записи по общей сессии. */
static int drive(StyxClient *client, Fixture *fixture, int index, StyxRpcStatus *local, int64_t *remote)
{
    *local = styxrpc_bulk_fifo_step(fixture->transfers[index].client_end, fixture->client_port);
    return invoke(client, index, remote) && styxrpc_messages_pump(fixture->client_port) != STYXRPC_INVALID;
}


/* EN: Fill at most one test buffer and attempt a single FIFO write.
 * RU: Заполнить один тестовый буфер и выполнить одну попытку записи. */
static StyxRpcStatus send_bytes(Transfer *item)
{
    unsigned char bytes[CHUNK];
    for (size_t i = 0; i < sizeof(bytes); ++i)
    {
        bytes[i] = pattern(item->sent + i);
    }
    size_t used;
    StyxRpcStatus status = styxrpc_bulk_fifo_send(item->sender, bytes, sizeof(bytes), &used);
    item->sent += used;
    return item->sent <= item->length ? status : STYXRPC_INVALID;
}


/* EN: Fill one data FIFO until its receiver's backpressure is observable.
 * RU: Заполнить FIFO до появления подпора на стороне приёмника. */
static int fill(Transfer *item)
{
    StyxRpcStatus status;
    do
    {
        status = send_bytes(item);
    } while (status == STYXRPC_OK && item->sent < item->length);
    return status == STYXRPC_MORE && item->sent && item->sent < item->length;
}


/* EN: Wait indefinitely on the full FIFO. Cancellation must wake this worker.
 * RU: Ждать заполненный FIFO без тайм-аута. Отмена должна пробудить работника. */
static void *blocked_writer(void *opaque)
{
    Transfer *item = opaque;
    return styxrpc_bulk_fifo_wait(item->sender, -1) == STYXRPC_INVALID ? item : NULL;
}


/* EN: Retire a full FIFO while a producer can be waiting on its data descriptor.
 * RU: Отменить заполненный FIFO, пока отправитель может ждать его дескриптор. */
static int cancel_writer(Transfer *item)
{
    pthread_t writer;
    if (!fill(item) || pthread_create(&writer, NULL, blocked_writer, item))
    {
        return 0;
    }
    styxrpc_bulk_fifo_cancel(item->client_end);
    void *result = NULL;
    return pthread_join(writer, &result) == 0 && result == item;
}


/* EN: Verify the exact bytes obtained from one FIFO read.
 * RU: Проверить байты, полученные за одно чтение FIFO. */
static StyxRpcStatus recv_bytes(Transfer *item)
{
    unsigned char bytes[CHUNK];
    size_t used;
    StyxRpcStatus status = styxrpc_bulk_fifo_recv(item->receiver, bytes, sizeof(bytes), &used);
    for (size_t i = 0; i < used; ++i)
    {
        if (bytes[i] != pattern(item->received + i))
        {
            return STYXRPC_INVALID;
        }
    }
    item->received += used;
    return item->received <= item->length ? status : STYXRPC_INVALID;
}


/* EN: Finish one stream on its producer thread, waiting only on its FIFO.
 * RU: Закончить передачу в потоке отправителя с ожиданием только своего FIFO. */
static void *produce(void *opaque)
{
    Transfer *item = opaque;
    while (item->sent < item->length)
    {
        StyxRpcStatus status = send_bytes(item);
        if (status == STYXRPC_INVALID ||
            (status == STYXRPC_MORE && styxrpc_bulk_fifo_wait(item->sender, 1000) != STYXRPC_OK))
        {
            return NULL;
        }
    }
    return item;
}


/* EN: Drain two independent producer threads and verify interleaved byte streams.
 * RU: Прочитать потоки от двух независимых отправителей и сверить чередующиеся данные. */
static int drain(Transfer *forward, Transfer *reverse)
{
    Transfer *items[] = {forward, reverse};
    pthread_t workers[2];
    size_t started = 0;
    while (started < 2 && !pthread_create(&workers[started], NULL, produce, items[started]))
    {
        ++started;
    }
    int good = started == 2;
    while (good && (forward->received != forward->length || reverse->received != reverse->length))
    {
        uint64_t before = forward->received + reverse->received;
        good = recv_bytes(forward) != STYXRPC_INVALID && recv_bytes(reverse) != STYXRPC_INVALID;
        if (good && before == forward->received + reverse->received)
        {
            StyxRpcBulkFifo *waiter = forward->received < forward->length ? forward->receiver : reverse->receiver;
            good = styxrpc_bulk_fifo_wait(waiter, 1000) == STYXRPC_OK;
        }
    }
    if (!good)
    {
        styxrpc_bulk_fifo_cancel(forward->sender);
        styxrpc_bulk_fifo_cancel(reverse->sender);
    }
    for (size_t i = 0; i < started; ++i)
    {
        void *result = NULL;
        if (pthread_join(workers[i], &result) || result != items[i])
        {
            good = 0;
        }
    }
    return good;
}


/* EN: Require both owners to reach the given terminal status via real messages.
 * RU: Проверить конечный статус обоих владельцев после доставки настоящих сообщений. */
static int settle(StyxClient *client, Fixture *fixture, int index, StyxRpcStatus target)
{
    for (int attempt = 0; attempt < 12; ++attempt)
    {
        StyxRpcStatus local;
        int64_t remote;
        if (!drive(client, fixture, index, &local, &remote))
        {
            return 0;
        }
        if (local == target && remote == target)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Fill one FIFO without its reader, move the opposite stream concurrently,
 * and verify integrity and control completion of both. The third offer is empty.
 * RU: Заполнить один FIFO без читателя, параллельно передать встречный поток и
 * проверить байты и завершение обоих обменов. Третья передача пустая. */
static int exercise(StyxClient *client, Fixture *fixture)
{
    for (int i = 0; i < COUNT; ++i)
    {
        StyxRpcStatus local;
        int64_t remote;
        if (!drive(client, fixture, i, &local, &remote) ||
            !drive(client, fixture, i, &local, &remote))
        {
            return 0;
        }
    }
    Transfer *forward = &fixture->transfers[0];
    Transfer *reverse = &fixture->transfers[1];
    int64_t echo;
    if (!fill(forward) ||
        !invoke(client, 44, &echo) || echo != 45 || send_bytes(reverse) != STYXRPC_OK || !reverse->sent)
    {
        return 0;
    }
    Transfer *cancelled = &fixture->transfers[3];
    if (!cancel_writer(cancelled) || !settle(client, fixture, 3, STYXRPC_INVALID) ||
        recv_bytes(cancelled) != STYXRPC_INVALID ||
        !invoke(client, 10, &echo) || echo != 11)
    {
        return 0;
    }
    return drain(forward, reverse) && forward->sent == LARGE && forward->received == LARGE &&
        reverse->sent == LARGE && reverse->received == LARGE &&
        settle(client, fixture, 0, STYXRPC_OK) && settle(client, fixture, 1, STYXRPC_OK) &&
        settle(client, fixture, 2, STYXRPC_OK);
}


/* EN: Allocate exact pairs beforehand and assign producer and consumer owners.
 * RU: Заранее выделить точные пары и назначить владельцев записи и чтения. */
static int prepare(Fixture *fixture)
{
    for (size_t i = 0; i < COUNT; ++i)
    {
        Transfer *item = &fixture->transfers[i];
        item->length = i == 2 ? 0 : i == 3 ? HUGE : LARGE;
        if (!styxrpc_bulk_fifo_create(FIRST_ID + i, item->length, &item->sender, &item->receiver))
        {
            return 0;
        }
        item->client_end = i == 1 ? item->receiver : item->sender;
        item->server_end = i == 1 ? item->sender : item->receiver;
    }
    return 1;
}


/* EN: Run the real mounted session and join the provider before closing the pairs.
 * RU: Выполнить обмен в смонтированной сессии и дождаться сервера перед закрытием пар. */
static int run(Fixture *fixture)
{
    int fd[2];
    StyxRpcScalarModule module;
    const StyxRpcExport exports[] = {{"tick", STYXRPC_INT_SIGNATURE, tick, fixture}};
    if (styxrpc_scalar_module_init(&module, "bulk.dis", exports, 1) != STYXRPC_OK ||
        socketpair(AF_UNIX, SOCK_STREAM, 0, fd))
    {
        return 0;
    }
    fixture->server = styxrpc_server_create(phyposixfd(fd[1], CAPS), &styxrpc_scalar_module_tree, &module);
    pthread_t owner;
    Control provider = {fixture, 1};
    if (!fixture->server || !publish(fixture, &provider) || pthread_create(&owner, NULL, dispatch, fixture))
    {
        styxrpc_server_destroy(fixture->server);
        close(fd[0]);
        return 0;
    }
    StyxClient *client = styxclientmountfd(fd[0], 1024, "bulk", "", 1000, 8);
    Control caller = {fixture, 0};
    int good = client && open_control(client, &caller) && exercise(client, fixture);
    styxrpc_messages_close(fixture->client_port);
    styxclientshutdown(client);
    styxclientfree(client);
    pthread_join(owner, NULL);
    return good;
}


/* EN: Count the process's open descriptors, including the temporary directory fd.
 * RU: Подсчитать открытые дескрипторы процесса вместе с временным fd каталога. */
static int descriptors(void)
{
    DIR *dir = opendir("/proc/self/fd");
    if (!dir)
    {
        return -1;
    }
    int count = 0;
    while (readdir(dir))
    {
        ++count;
    }
    closedir(dir);
    return count;
}


/* EN: Verify the FIFO fixture and release all allocated endpoints.
 * RU: Проверить обмен через FIFO и освободить все выделенные концы. */
int main(void)
{
    int before = descriptors();
    Fixture fixture = {0};
    int good = prepare(&fixture) && run(&fixture);
    for (size_t i = 0; i < COUNT; ++i)
    {
        styxrpc_bulk_fifo_close(fixture.transfers[i].sender);
        styxrpc_bulk_fifo_close(fixture.transfers[i].receiver);
    }
    good = good && before >= 0 && descriptors() == before;
    puts(good ? "PASS two bulk FIFOs, control during backpressure, empty transfer and ABORT" : "FAIL bulk FIFO");
    return good ? 0 : 1;
}
