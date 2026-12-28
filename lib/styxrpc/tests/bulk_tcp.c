/* Copyright (c) 2026 bhgv
 * EN: Drive dedicated TLS data streams across processes sharing TCP UniBus control.
 * RU: Проверить отдельные потоки TLS между процессами с общим управлением UniBus по TCP.
 */
#include "styxrpc/bulk_tcp.h"
#include "styxrpc/messages.h"
#include "styxrpc/scalar_client.h"
#include "styxrpc/scalar_module.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include "drivers/posix/tcp.h"
#include <openssl/rand.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define COUNT 6                                  /* Fixture count. / Число обменов. */
#define FIRST_ID UINT64_C(0x100000030)            /* First transfer ID. / Первый ID. */
#define LARGE (3U * 1024U * 1024U + 17U)           /* Default test bytes. / Обычный размер. */
#define OVER_4GIB (UINT64_C(0x100000000) + 17U)   /* First stream in extended mode. / Длинный тест. */
#define HUGE UINT64_C(200000000000)              /* Advertised before failure. / Заявлено перед сбоем. */
#define CAPS (PHY_STREAM | PHY_ORDERED | PHY_RELIABLE) /* Ordered control stream. / Поток управления. */

typedef struct Transfer
{
    StyxRpcBulkTcp *end; /* Owned local endpoint. / Свой конец обмена. */
    uint64_t length;   /* Advertised exact count. / Заявленный точный размер. */
    uint64_t bytes;    /* Accessed after worker join. / Читается после выхода работника. */
    int fail;          /* Fail the source after a prefix. / Сбой источника после префикса. */
    int pause;         /* Test-only source gate. / Тестовая пауза источника. */
    int entered;       /* The paused worker reached produce. / Работник вызвал produce. */
} Transfer;

typedef struct Fixture
{
    StyxRpcMessagePort *port;   /* Borrowed by its owner. / Порт заимствован владельцем. */
    Transfer transfers[COUNT]; /* Local endpoints. / Местные концы. */
    uint64_t forward_bytes;    /* Forward stream length. / Размер прямого потока. */
} Fixture;


/* EN: Return a deterministic byte, including variations beyond 64 KiB.
 * RU: Вернуть фиксированный байт с изменениями и за пределами 64 КиБ. */
static unsigned char pattern(uint64_t position)
{
    return (unsigned char)(position ^ (position >> 9) ^ (position >> 18));
}


/* EN: Produce deliberately short reads, with optional pause or simulated disk failure.
 * RU: Создать короткие чтения с паузой либо имитацией ошибки чтения диска. */
static size_t produce(void *opaque, void *target, size_t capacity)
{
    Transfer *item = opaque;
    unsigned char *bytes = target;
    if (item->fail && item->bytes >= 100000)
    {
        return 0;
    }
    __atomic_store_n(&item->entered, 1, __ATOMIC_RELEASE);
    while (__atomic_load_n(&item->pause, __ATOMIC_ACQUIRE))
    {
        usleep(1000);
    }
    size_t size = capacity > 7653 ? 7653 : capacity;
    for (size_t i = 0; i < size; ++i)
    {
        bytes[i] = pattern(item->bytes + i);
    }
    item->bytes += size;
    return size;
}


/* EN: Verify every byte received in this process.
 * RU: Проверить каждый байт, принятый этим процессом. */
static int consume(void *opaque, const void *source, size_t size)
{
    Transfer *item = opaque;
    const unsigned char *bytes = source;
    for (size_t i = 0; i < size; ++i)
    {
        if (bytes[i] != pattern(item->bytes + i))
        {
            return 0;
        }
    }
    item->bytes += size;
    return 1;
}


/* EN: Dispatch by full transfer identity on the common message port.
 * RU: Направить запись общего порта по полному ID обмена. */
static int recv_control(StyxRpcMessagePort *port, void *opaque, const void *payload, size_t size)
{
    Fixture *fixture = opaque;
    StyxRpcBulkRecord record;
    if (!styxrpc_bulk_control_read(payload, size, &record) ||
        record.id < FIRST_ID || record.id - FIRST_ID >= COUNT)
    {
        return 0;
    }
    return styxrpc_bulk_tcp_control_recv(port, fixture->transfers[record.id - FIRST_ID].end, payload, size);
}


/* EN: Store the server's control port once the client opens it.
 * RU: Сохранить порт управления после открытия клиентом. */
static void opened(StyxRpcMessagePort *port, void *opaque)
{
    Fixture *fixture = opaque;
    fixture->port = port;
}


/* EN: Step one remote endpoint or respond to an independent scalar call.
 * RU: Обслужить удалённый конец либо ответить на независимый скалярный вызов. */
static int tick(void *opaque, int64_t argument, int64_t *result)
{
    Fixture *fixture = opaque;
    *result = argument >= 0 && argument < COUNT ?
        styxrpc_bulk_tcp_step(fixture->transfers[argument].end, fixture->port) : argument + 1;
    return 1;
}


/* EN: Prepare disjoint sets of endpoints and break the key for one receiver.
 * RU: Подготовить независимые концы и подменить ключ одного приёмника. */
static int prepare(Fixture *fixture, unsigned char keys[][STYXRPC_BULK_TCP_KEY_BYTES],
    int provider)
{
    for (int i = 0; i < COUNT; ++i)
    {
        Transfer *item = &fixture->transfers[i];
        int sender = provider == (i == 1);
        item->length = i == 0 ? fixture->forward_bytes : i == 2 ? 0 : i >= 4 ? HUGE : LARGE;
        item->pause = (i == 0 || i == 5) && sender;
        item->fail = i == 4 && sender;
        StyxRpcBulkTcpConfig config = {
            .id = FIRST_ID + (unsigned)i, .length = item->length, .address = "127.0.0.1",
            .key = keys[i], .buffer_bytes = sender ? 9173 : 2759, .idle_ms = 5000,
            .produce = sender ? produce : NULL, .consume = sender ? NULL : consume,
            .state = item};
        item->end = styxrpc_bulk_tcp_create(&config);
        if (!item->end)
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Join workers before checking local byte counts.
 * RU: Дождаться выхода работников перед проверкой количества байтов. */
static int retire(Fixture *fixture, int provider, int good)
{
    __atomic_store_n(&fixture->transfers[0].pause, 0, __ATOMIC_RELEASE);
    __atomic_store_n(&fixture->transfers[5].pause, 0, __ATOMIC_RELEASE);
    for (int i = 0; i < COUNT; ++i)
    {
        styxrpc_bulk_tcp_close(fixture->transfers[i].end);
        uint64_t bytes = fixture->transfers[i].bytes;
        int valid = i < 2 ? bytes == fixture->transfers[i].length :
            i < 4 || (i == 5 && provider) ? bytes == 0 :
            i == 4 ? bytes <= 120000 && (provider || bytes >= 100000) : bytes <= 7653;
        if (!valid)
        {
            fprintf(stderr, "%s transfer %d: unexpected byte count %llu\n",
                provider ? "provider" : "caller", i, (unsigned long long)bytes);
            good = 0;
        }
    }
    return good;
}


/* EN: Publish the TCP-backed StyxRPC control in the separate provider process.
 * RU: Опубликовать управление StyxRPC через TCP в отдельном процессе. */
static int serve(int fd, Fixture *fixture)
{
    StyxRpcScalarModule module;
    const StyxRpcExport exports[] = {{"tick", STYXRPC_INT_SIGNATURE, tick, fixture}};
    if (fd < 0 || styxrpc_scalar_module_init(&module, "bulk.dis", exports, 1) != STYXRPC_OK)
    {
        return 0;
    }
    StyxRpcServer *server = styxrpc_server_create(phyposixfd(fd, CAPS), &styxrpc_scalar_module_tree, &module);
    StyxRpcMessageType type = {STYXRPC_BULK_TCP_TYPE, STYXRPC_BULK_TCP_VERSION, 11, recv_control, fixture};
    StyxRpcMessageSpec spec = {&type, 1, opened, NULL, fixture};
    int good = server && styxrpc_messages_publish(server, "bulk", &spec) == STYXRPC_OK;
    if (good)
    {
        while (styxrpc_server_step(server))
        {
        }
    }
    styxrpc_server_destroy(server);
    return good;
}


/* EN: Probe the independent standard StyxRPC call path and drive the remote control owner.
 * RU: Проверить независимый путь вызова StyxRPC и обслужить удалённого владельца порта. */
static int invoke(StyxClient *client, int64_t argument, int64_t *result)
{
    return styxrpc_scalar_invoke(client, "mounted/bulk.dis", "tick", STYXRPC_INT_SIGNATURE,
        argument, 2000, result) == STYXRPC_CALL_OK;
}


/* EN: Keep the forward producer paused until reverse transfer and a scalar probe complete.
 * RU: Удерживать первый источник, пока не завершатся встречный поток и скалярный вызов. */
static int exercise(StyxClient *client, Fixture *fixture)
{
    StyxRpcStatus local[COUNT] = {0};
    int64_t remote[COUNT] = {0};
    Transfer *paused = &fixture->transfers[0];
    int independent = 0;
    Transfer *cancelled = &fixture->transfers[5];
    int abort_requested = 0;
    for (unsigned attempt = 0; attempt < 20000; ++attempt)
    {
        unsigned done = 0;
        for (int i = 0; i < COUNT; ++i)
        {
            local[i] = styxrpc_bulk_tcp_step(fixture->transfers[i].end, fixture->port);
            if (!invoke(client, i, &remote[i]) || styxrpc_messages_pump(fixture->port) == STYXRPC_INVALID)
            {
                return 0;
            }
            if (local[i] == STYXRPC_MORE || remote[i] == STYXRPC_MORE)
            {
                continue;
            }
            int valid = i < 3 ? local[i] == STYXRPC_OK && remote[i] == STYXRPC_OK :
                i == 5 ? local[i] == STYXRPC_CANCELLED && remote[i] == STYXRPC_CANCELLED :
                local[i] == STYXRPC_INVALID && (remote[i] == STYXRPC_INVALID || remote[i] == STYXRPC_CANCELLED);
            if (!valid)
            {
                fprintf(stderr, "transfer %d: local %d remote %lld\n", i, local[i], (long long)remote[i]);
                return 0;
            }
            ++done;
        }
        if (!abort_requested && __atomic_load_n(&cancelled->entered, __ATOMIC_ACQUIRE))
        {
            styxrpc_bulk_tcp_cancel(cancelled->end);
            abort_requested = 1;
        }
        if (!independent && local[1] == STYXRPC_OK && remote[1] == STYXRPC_OK &&
            __atomic_load_n(&paused->entered, __ATOMIC_ACQUIRE))
        {
            int64_t echo;
            independent = local[0] == STYXRPC_MORE && remote[0] == STYXRPC_MORE &&
                invoke(client, 44, &echo) && echo == 45;
            __atomic_store_n(&paused->pause, 0, __ATOMIC_RELEASE);
            if (!independent)
            {
                return 0;
            }
        }
        if (done == COUNT)
        {
            return independent && abort_requested;
        }
        usleep(1000);
    }
    for (int i = 0; i < COUNT; ++i)
    {
        fprintf(stderr, "transfer %d at timeout: local %d remote %lld\n", i, local[i], (long long)remote[i]);
    }
    return 0;
}


/* EN: Mount the client on TCP with a PDU size much smaller than the data transfers.
 * RU: Смонтировать TCP-клиент с размером PDU значительно меньше объёма обмена. */
static int run_client(int fd, Fixture *fixture)
{
    if (fd < 0)
    {
        return 0;
    }
    StyxClient *client = styxclientmountfd(fd, 1024, "bulk", "", 2000, 8);
    StyxRpcMessageType type = {STYXRPC_BULK_TCP_TYPE, STYXRPC_BULK_TCP_VERSION, 7, recv_control, fixture};
    StyxRpcMessageSpec spec = {&type, 1, NULL, NULL, NULL};
    int good = client && styxrpc_messages_open_at(client, "bulk", &spec, &fixture->port) == STYXRPC_OK &&
        exercise(client, fixture);
    styxrpc_messages_close(fixture->port);
    styxclientshutdown(client);
    styxclientfree(client);
    return good;
}


/* EN: Fork before making endpoints or starting any data workers.
 * RU: Разделить процессы до создания концов и запуска работников данных. */
int main(int argc, char **argv)
{
    uint64_t forward_bytes = LARGE;
    if (argc == 2 && !strcmp(argv[1], "--over-4gib"))
    {
        forward_bytes = OVER_4GIB;
    }
    else if (argc != 1)
    {
        return 2;
    }
    unsigned char keys[COUNT][STYXRPC_BULK_TCP_KEY_BYTES];
    if (RAND_bytes(keys[0], sizeof(keys)) != 1)
    {
        return 1;
    }
    unsigned port;
    int listener = phytcplisten("127.0.0.1", "0", &port);
    if (listener < 0)
    {
        perror("listen control");
        return 1;
    }
    Fixture fixture = {.forward_bytes = forward_bytes};
    pid_t provider = fork();
    if (provider < 0)
    {
        close(listener);
        return 1;
    }
    if (provider == 0)
    {
        keys[3][0] ^= 0x80;
        int fd = phytcpaccept(listener);
        close(listener);
        int good = prepare(&fixture, keys, 1) && serve(fd, &fixture);
        return retire(&fixture, 1, good) ? 0 : 1;
    }
    close(listener);
    char service[16];
    snprintf(service, sizeof(service), "%u", port);
    int fd = phytcpdial("127.0.0.1", service, 2000);
    int good = prepare(&fixture, keys, 0) && run_client(fd, &fixture);
    good = retire(&fixture, 0, good);
    int status;
    int child_ok = waitpid(provider, &status, 0) == provider && WIFEXITED(status) && WEXITSTATUS(status) == 0;
    if (good && child_ok)
    {
        printf("PASS %llu forward bytes, reverse stream, control, empty stream, wrong key, source failure, cancel\n",
            (unsigned long long)forward_bytes);
        return 0;
    }
    return 1;
}
