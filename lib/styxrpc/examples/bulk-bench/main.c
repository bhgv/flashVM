/* Copyright (c) 2026 bhgv
 * EN: Run the sender or receiver of a dedicated TCP benchmark over a real Styx control link.
 * RU: Запускать отправителя или приёмника тестовых потоков TCP с управлением через Styx.
 */
#define _POSIX_C_SOURCE 200809L
#include "transfer.h"
#include "styxrpc/scalar_client.h"
#include "styxrpc/scalar_module.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include "drivers/posix/tcp.h"
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/eventfd.h>
#include <time.h>
#include <unistd.h>

#define CONTROL_MSIZE 1024             /* Styx control message size. / Размер сообщения управления. */
#define IDLE_PROBES 32                 /* Baseline scalar samples. / Число проб без нагрузки. */
#define PROBE_PERIOD_NS INT64_C(250000000) /* Nominal scalar sampling period. / Период проб. */
#define CAPS (PHY_STREAM | PHY_ORDERED | PHY_RELIABLE) /* Ordered TCP carrier. / Упорядоченный TCP. */


/* EN: Return CLOCK_MONOTONIC nanoseconds or -1 on failure. No shared clock required.
 * RU: Вернуть наносекунды CLOCK_MONOTONIC либо -1 при сбое. Общие часы не нужны. */
static int64_t now_ns(void)
{
    struct timespec time;
    return clock_gettime(CLOCK_MONOTONIC, &time) ? -1 : (int64_t)time.tv_sec * INT64_C(1000000000) + time.tv_nsec;
}


/* EN: Return one admitted scalar argument unchanged, independently of the bulk workers.
 * RU: Вернуть принятый аргумент без изменения, независимо от работников данных. */
static int echo(void *context, int64_t argument, int64_t *result)
{
    (void)context;
    *result = argument;
    return 1;
}


/* EN: Store the borrowed control port for its receiver owner.
 * RU: Сохранить заимствованный порт управления у владельца приёмника. */
static void opened(StyxRpcMessagePort *port, void *context)
{
    BulkRun *run = context;
    run->port = port;
}


/* EN: Retire the borrowed port when the client clunks its fid.
 * RU: Снять заимствование порта при clunk клиентского fid. */
static void closed(StyxRpcMessagePort *port, void *context)
{
    BulkRun *run = context;
    if (run->port == port)
    {
        run->port = NULL;
    }
}


/* EN: Consume the TCP descriptor and drive the provider until the caller closes its session.
 * RU: Принять TCP-дескриптор и обслуживать провайдер до закрытия сессии клиентом. */
static int serve(BulkRun *run, int fd)
{
    const StyxRpcExport exports[] = {{"echo", STYXRPC_INT_SIGNATURE, echo, NULL}};
    StyxRpcScalarModule module;
    if (fd < 0)
    {
        return 0;
    }
    if (styxrpc_scalar_module_init(&module, "measure.dis", exports, 1) != STYXRPC_OK)
    {
        close(fd);
        return 0;
    }
    StyxRpcServer *server = styxrpc_server_create(phyposixfd(fd, CAPS), &styxrpc_scalar_module_tree, &module);
    const StyxRpcMessageType type = {STYXRPC_BULK_TCP_TYPE, STYXRPC_BULK_TCP_VERSION, 11, bulk_bench_recv, run};
    const StyxRpcMessageSpec spec = {&type, 1, opened, closed, run};
    int good = server && styxrpc_messages_publish(server, "bulk", &spec) == STYXRPC_OK;
    if (good)
    {
        run->server_wake = styxrpc_server_pin_wake(server);
        good = run->server_wake != NULL;
    }
    while (good && styxrpc_server_step(server))
    {
        good = !run->port || bulk_bench_step(run) != STYXRPC_INVALID;
    }
    styxrpc_server_destroy(server);
    return good;
}


/* EN: Measure one scalar round trip on the same Styx client used by UniBus control.
 * RU: Измерить скалярный вызов на том же клиенте Styx, что и управление UniBus. */
static int probe(StyxClient *client, int idle_ms, const char *phase, int64_t *finished)
{
    int64_t start = now_ns();
    int64_t token = start % INT64_C(2147483648);
    int64_t result;
    if (start < 0 || styxrpc_scalar_invoke(client, "mounted/measure.dis", "echo", STYXRPC_INT_SIGNATURE,
        token, idle_ms, &result) != STYXRPC_CALL_OK || result != token)
    {
        fprintf(stderr, "%s scalar round trip failed\n", phase);
        return 0;
    }
    *finished = now_ns();
    return *finished >= start && printf("RTT %s %" PRId64 "\n", phase, *finished - start) >= 0;
}


/* EN: Wait for an I/O or worker signal, or until the next scalar sample is due.
 * RU: Дождаться сигнала ввода-вывода или работника либо срока следующей пробы. */
static int wait_sender(int fd, int64_t remaining)
{
    int timeout = (int)((remaining + 999999) / 1000000);
    struct pollfd ready = {.fd = fd, .events = POLLIN};
    int status = poll(&ready, 1, timeout);
    if (status > 0 && (ready.revents & POLLIN))
    {
        eventfd_t counter;
        int result = eventfd_read(fd, &counter);
        return result == 0 || errno == EINTR || errno == EAGAIN;
    }
    return !status || (status < 0 && errno == EINTR);
}


/* EN: Time all accepted streams until the last confirmed DONE. Sample control
 * before negotiation and while the transfer is pending.
 * RU: Измерить все потоки от запроса до последнего подтверждения DONE. Измерять
 * управление до согласования и пока обмен продолжается. */
static int measure(StyxClient *client, BulkRun *run, int probe_wait, int64_t *duration)
{
    int64_t timestamp;
    for (int i = 0; i < IDLE_PROBES; ++i)
    {
        if (!probe(client, probe_wait, "idle", &timestamp))
        {
            return 0;
        }
    }
    int64_t start = now_ns();
    int64_t next = start;
    if (start < 0)
    {
        return 0;
    }
    while (styxrpc_messages_pump(run->port) != STYXRPC_INVALID)
    {
        StyxRpcStatus status = bulk_bench_step(run);
        if (status == STYXRPC_INVALID || styxrpc_messages_flush(run->port) == STYXRPC_INVALID)
        {
            return 0;
        }
        timestamp = now_ns();
        if (timestamp < start)
        {
            return 0;
        }
        if (status == STYXRPC_OK)
        {
            *duration = timestamp - start;
            return *duration > 0;
        }
        if (timestamp >= next)
        {
            if (!probe(client, probe_wait, "loaded", &timestamp))
            {
                return 0;
            }
            next = timestamp + PROBE_PERIOD_NS;
        }
        if (!wait_sender(run->client_wake, next - timestamp))
        {
            return 0;
        }
    }
    return 0;
}


/* EN: Mount the sender's TCP session and install evented message I/O. Consume fd.
 * RU: Смонтировать TCP-сессию отправителя и включить событийный обмен. Принять fd. */
static int send_data(BulkRun *run, int fd, int64_t *duration)
{
    if (fd < 0)
    {
        return 0;
    }
    int wait = (unsigned)run->idle_ms > STYXRPC_SCALAR_WAIT_MAX_MS ?
        (int)STYXRPC_SCALAR_WAIT_MAX_MS : run->idle_ms;
    StyxClient *client = styxclientmountfd(fd, CONTROL_MSIZE, "bulk", "", wait, 8);
    const StyxRpcMessageType type = {STYXRPC_BULK_TCP_TYPE, STYXRPC_BULK_TCP_VERSION, 7, bulk_bench_recv, run};
    const StyxRpcMessageSpec spec = {&type, 1, NULL, NULL, NULL};
    int good = client && styxrpc_messages_open_at(client, "bulk", &spec, &run->port) == STYXRPC_OK &&
        styxrpc_messages_evented(run->port, bulk_bench_wake, run) == STYXRPC_OK && measure(client, run, wait, duration);
    styxrpc_messages_close(run->port);
    styxclientshutdown(client);
    styxclientfree(client);
    return good;
}


/* EN: Accept decimal integers without sign or whitespace, within the specified bound.
 * RU: Принять десятичные целые без знака и пробелов в заданных пределах. */
static int parse(const char *text, uint64_t maximum, uint64_t *value)
{
    if (!text[0] || text[strspn(text, "0123456789")])
    {
        return 0;
    }
    errno = 0;
    uintmax_t input = strtoumax(text, NULL, 10);
    if (errno || input > maximum)
    {
        return 0;
    }
    *value = (uint64_t)input;
    return 1;
}


/* EN: Announce and accept one incoming control TCP connection. Return owned fd or -1.
 * RU: Объявить порт и принять одно входящее TCP-соединение управления. Вернуть fd или -1. */
static int accept_control(const char *address, const char *service)
{
    unsigned port;
    int listener = phytcplisten(address, service, &port);
    if (listener < 0)
    {
        return -1;
    }
    int fd = -1;
    if (printf("READY %u\n", port) >= 0 && !fflush(stdout))
    {
        fd = phytcpaccept(listener);
    }
    close(listener);
    return fd;
}


/* EN: Read the Linux VmHWM for this executable's address space in KiB.
 * RU: Прочитать Linux VmHWM адресного пространства этого процесса в КиБ. */
static long peak_rss(void)
{
    FILE *status = fopen("/proc/self/status", "r");
    if (!status)
    {
        return 0;
    }
    long peak = 0;
    char row[128];
    while (fgets(row, sizeof(row), status))
    {
        if (!strncmp(row, "VmHWM:", 6) && sscanf(row + 6, "%ld", &peak) == 1)
        {
            break;
        }
    }
    fclose(status);
    return peak;
}


/* EN: Set up one role, consume the key descriptor and report actual completion only after join.
 * RU: Настроить одну роль, принять дескриптор ключей и подтвердить завершение после join. */
int main(int argc, char **argv)
{
    uint64_t port, key_fd, total, lanes, buffer, idle;
    int sender = argc == 9 && !strcmp(argv[1], "send");
    if (argc != 9 || (!sender && strcmp(argv[1], "recv")) ||
        !parse(argv[3], 65535, &port) || (sender && !port) ||
        !parse(argv[4], INT_MAX, &key_fd) || key_fd < 3 || !parse(argv[5], UINT64_MAX, &total) || !total ||
        !parse(argv[6], SIZE_MAX, &lanes) || !lanes || lanes > total ||
        !parse(argv[7], SIZE_MAX, &buffer) || !buffer || !parse(argv[8], INT_MAX, &idle) || !idle)
    {
        fputs("usage: styxrpc-bulk-bench send|recv ADDRESS PORT KEY_FD BYTES LANES BUFFER_BYTES IDLE_MS\n", stderr);
        return 2;
    }
    BulkRun run = {.idle_ms = (int)idle, .client_wake = sender ? eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK) : -1};
    int good = (!sender || run.client_wake >= 0) &&
        bulk_bench_prepare(&run, (size_t)lanes, total, (size_t)buffer, (int)key_fd, argv[2], sender);
    close((int)key_fd);
    int64_t duration = 0;
    if (good)
    {
        good = sender ? send_data(&run, phytcpdial(argv[2], argv[3], run.idle_ms), &duration) :
            serve(&run, accept_control(argv[2], argv[3]));
    }
    good = bulk_bench_retire(&run) && good;
    if (run.client_wake >= 0)
    {
        close(run.client_wake);
    }
    styxphywakefree(run.server_wake);
    long peak = peak_rss();
    if (!good || peak <= 0)
    {
        fputs("bulk benchmark did not complete\n", stderr);
        return 1;
    }
    printf("RESULT %s %" PRIu64 " %" PRId64 " %ld\n", argv[1], total, duration, peak);
    return 0;
}
