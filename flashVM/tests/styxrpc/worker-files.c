/* Copyright (c) 2026 bhgv
 * EN: Exercise the real paired worker setup, ordinary files and cancellation on a Styx wire.
 * RU: Проверить настоящую настройку парной задачи, обычные файлы и отмену в обмене Styx.
 */
#define _POSIX_C_SOURCE 200809L
#include "movie-assets.h"
#include "../../src/styxrpc/playback_internal.h"
#include "flashvm/channel.h"
#include "flashvm/execution.h"
#include "flashvm/filesystem.h"
#include "flashvm/gc.h"
#include "flashvm/worker.h"
#include "flashvm/standard.h"
#include "flashvm/async.h"
#include "styxrpc/vfs_client.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define WAIT_ATTEMPTS 600U /* 3-second fixture gate, independent of the worker deadline. */
#define WAIT_NS 5000000L /* Five milliseconds between test condition checks. */

typedef struct Provider Provider; /* Lifetime extends until the server joins. */

typedef struct TestFile
{
    Provider *provider; /* Borrowed by this immutable cookie. */
    int blocked;        /* Nonzero for the deferred file. */
} TestFile;

struct Provider
{
    TestFile data, pending; /* Distinct stable opened cookie identities. */
    unsigned char value;    /* One mutable byte, server-thread owned. */
    int started;            /* Atomic: read callback entered. */
    int flushed;            /* Atomic: exact read request retired. */
};

typedef struct WorkerCase
{
    FVM_StyxRpcPlayback routes; /* Borrowed by the actual paired setup until join. */
    int blocked;                /* Nonzero to test a cancellable read. */
    FVM_Channel *retained;       /* Owned file reference transferred after join. */
} WorkerCase;

static const StyxRpcNode nodes[] = {
    {{0, "", 0555, 1}, 0, 0, 1},
    {{1, "value", 0666, 0}, 0, 1, 0},
    {{2, "blocked", 0444, 0}, 0, 1, 0}
}; /* Independent provider, deliberately absent native paths. */

static const struct timespec delay = {0, WAIT_NS}; /* Fixture polling interval. */


/* EN: Return a borrowed visible entry at index in the root.
 * RU: Вернуть заимствованную видимую запись корня по index. */
static const StyxRpcEntry *entry(void *state, uint64_t parent, size_t index)
{
    (void)state;
    return parent == 0 && index < 2 ? &nodes[index + 1].entry : NULL;
}


/* EN: Copy metadata for a stable fixture node id.
 * RU: Скопировать метаданные устойчивого узла id. */
static int describe(void *state, uint64_t id, StyxRpcNode *out)
{
    (void)state;
    if (id >= sizeof(nodes) / sizeof(*nodes))
    {
        return 0;
    }
    *out = nodes[id];
    return 1;
}


/* EN: Admit ordinary read/write and blocked read, borrowing stable cookies.
 * RU: Допустить обычное чтение/запись и отложенное чтение, заимствуя устойчивые cookie. */
static int open_node(void *state, uint64_t id, unsigned access, void **cookie)
{
    Provider *provider = state;
    if (id == 1 && access && !(access & ~(STYXRPC_READ | STYXRPC_WRITE)))
    {
        *cookie = &provider->data;
        return 1;
    }
    if (id == 2 && access == STYXRPC_READ)
    {
        *cookie = &provider->pending;
        return 1;
    }
    return 0;
}


/* EN: Select just the blocked read for native deferred I/O.
 * RU: Выбрать только блокируемое чтение для нативного отложенного I/O. */
static unsigned defer_node(void *state, uint64_t id)
{
    (void)state;
    return id == 2 ? STYXRPC_READ : 0;
}


/* EN: A blocked read waits for a real Styx flush. The finite gate catches a missing stop.
 * RU: Блокируемое чтение ждёт настоящего Styx flush. Конечный срок обнаруживает отсутствие отмены. */
static int read_node(void *cookie, uint64_t offset, void *bytes, size_t size, size_t *used)
{
    TestFile *file = cookie;
    *used = 0;
    if (file->blocked)
    {
        __atomic_store_n(&file->provider->started, 1, __ATOMIC_RELEASE);
        for (unsigned i = 0; i < WAIT_ATTEMPTS; ++i)
        {
            if (styxrpc_server_io_cancelled())
            {
                __atomic_store_n(&file->provider->flushed, 1, __ATOMIC_RELEASE);
                break;
            }
            nanosleep(&delay, NULL);
        }
        return 0;
    }
    if (!offset && size)
    {
        *(unsigned char *)bytes = file->provider->value;
        *used = 1;
    }
    return 1;
}


/* EN: Commit one exact byte at offset zero, rejecting other writes.
 * RU: Записать один точный байт по смещению ноль, остальные записи отклонить. */
static int write_node(void *cookie, uint64_t offset, const void *bytes, size_t size, size_t *used)
{
    TestFile *file = cookie;
    *used = 0;
    if (file->blocked || offset || size != 1)
    {
        return 0;
    }
    file->provider->value = *(const unsigned char *)bytes;
    *used = 1;
    return 1;
}


/* EN: Stable cookies are borrowed; close consumes no provider storage.
 * RU: Cookie заимствованы; close не освобождает память поставщика. */
static void close_node(void *cookie)
{
    (void)cookie;
}

static const StyxRpcTree tree = {{entry, open_node, read_node, write_node, close_node}, describe};


/* EN: Check fs metadata and pagination; both paths must stay inside the attached tree.
 * RU: Проверить метаданные и страницы fs; оба пути обязаны идти в подключённое дерево. */
static int metadata(FVM_Context *context, FVM_Object *fs)
{
    FVM_Value args[3], result, item, name;
    if (fvm_value_string(args, "value") != FVM_OK ||
        fvm_object_call(context, fs, "stat", 1, args, &result) != FVM_OK ||
        result.type != FVM_VALUE_OBJECT ||
        fvm_object_get(context, result.object, "1", &item) != FVM_OK ||
        item.type != FVM_VALUE_NUMBER || item.number != 1 ||
        fvm_value_string(args, "/") != FVM_OK)
    {
        fputs("FAIL metadata stat\n", stderr);
        return 0;
    }
    fvm_value_number(args + 1, 1);
    fvm_value_number(args + 2, 1);
    const int ok = fvm_object_call(context, fs, "list", 3, args, &result) == FVM_OK &&
        result.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, result.object, "0", &item) == FVM_OK && item.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, item.object, "0", &name) == FVM_OK &&
        name.type == FVM_VALUE_STRING && !strcmp(name.string, "blocked");
    if (!ok)
    {
        fputs("FAIL metadata list\n", stderr);
    }
    return ok;
}


/* EN: Open, read, write and close fs, then observe the same byte through Channel.
 * Refusal of the decoy and root unmount must not reveal the native directory.
 * RU: Открыть, прочитать, записать и закрыть fs, затем проверить байт через Channel.
 * Отказ приманки и снятия корня не должны раскрыть локальный каталог. */
static int ordinary(FVM_Context *context, FVM_Object *fs, FVM_Channel **retained)
{
    FVM_Value args[2], file, result, item;
    FVM_Channel *channel = NULL;
    unsigned char byte = 0;
    size_t used = 0;
    int ok = metadata(context, fs) &&
        fvm_value_string(args, "local-only") == FVM_OK &&
        fvm_object_call(context, fs, "open", 1, args, &file) != FVM_OK &&
        fvm_channel_open_file_in(context, "local-only", "r", &channel) != FVM_OK &&
        !channel && fvm_filesystem_unmount(context, "/") == FVM_UNSUPPORTED &&
        fvm_value_string(args, "value") == FVM_OK &&
        fvm_value_string(args + 1, "rwo") == FVM_OK &&
        fvm_object_call(context, fs, "open", 2, args, &file) == FVM_OK &&
        file.type == FVM_VALUE_OBJECT && fvm_set_global(context, "heldFile", &file) == FVM_OK;
    if (!ok)
    {
        fputs("FAIL ordinary open or route\n", stderr);
        fvm_channel_release(channel);
        return 0;
    }
    fvm_value_number(args, 1);
    ok = fvm_object_call(context, file.object, "read", 1, args, &result) == FVM_OK &&
        result.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, result.object, "0", &item) == FVM_OK &&
        item.type == FVM_VALUE_NUMBER && item.number == 42;
    if (!ok)
    {
        fputs("FAIL ordinary read\n", stderr);
    }
    fvm_value_number(args, 0);
    ok = ok && fvm_object_call(context, file.object, "seek", 1, args, &result) == FVM_OK;
    if (!ok)
    {
        fputs("FAIL ordinary seek\n", stderr);
    }
    fvm_value_number(&item, 91);
    ok = ok && fvm_exec_literal_array(context, 1, &item, args) == FVM_OK &&
        fvm_object_call(context, file.object, "write", 1, args, &result) == FVM_OK &&
        result.type == FVM_VALUE_NUMBER && result.number == 1 &&
        fvm_object_call(context, file.object, "close", 0, NULL, &result) == FVM_OK &&
        fvm_channel_open_file_in(context, "/value", "r", &channel) == FVM_OK &&
        fvm_channel_file_read(channel, &byte, 1, &used) == FVM_OK && used == 1 && byte == 91;
    if (!ok)
    {
        fputs("FAIL ordinary write or channel\n", stderr);
        fvm_channel_release(channel);
    }
    else
    {
        *retained = channel;
    }
    return ok;
}


/* EN: Run in a real detached worker and use the exact setup installed by paired playback.
 * RU: Запустить в настоящем отделённом потоке точную настройку парного плеера. */
static FVM_Result inspect(FVM_Context *context, const FVM_Value *input, FVM_Value *out, void *state)
{
    WorkerCase *test = state;
    FVM_AsyncWorkerSetup setup = {0};
    FVM_Value fs, args[2], file, result;
    (void)input;
    setup.mode = test->routes.spec.mode;
    setup.install = fvm_styxrpc_worker_vfs;
    setup.state = &test->routes;
    FVM_Result status = fvm_async_worker_context(context, &setup);
    if (status != FVM_OK || fvm_get_global(context, "fs", &fs) != FVM_OK || fs.type != FVM_VALUE_OBJECT)
    {
        fprintf(stderr, "FAIL worker setup %d\n", status);
        return FVM_ERROR;
    }
    if (!test->blocked)
    {
        fvm_value_boolean(out, ordinary(context, fs.object, &test->retained));
        return FVM_OK;
    }
    if (fvm_value_string(args, "/blocked") != FVM_OK ||
        fvm_object_call(context, fs.object, "open", 1, args, &file) != FVM_OK ||
        file.type != FVM_VALUE_OBJECT || fvm_set_global(context, "heldFile", &file) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_number(args, 1);
    status = fvm_object_call(context, file.object, "read", 1, args, &result);
    /* EN/RU: A cancelled read never returns bytes / отменённое чтение не возвращает байты. */
    return status == FVM_OK ? FVM_INVALID_ARGUMENT : FVM_ERROR;
}


/* EN: Run and join a worker; on blocked read verify provider observed a flush before timeout.
 * RU: Запустить и завершить поток; при блокировке проверить получение flush поставщиком. */
static int run(WorkerCase *test, Provider *provider)
{
    FVM_Config config;
    FVM_Worker *worker = NULL;
    FVM_Value input, output;
    FVM_Result status = fvm_config_init(&config);
    if (status != FVM_OK)
    {
        fprintf(stderr, "FAIL worker config: %d\n", status);
        return 0;
    }
    fvm_value_undefined(&input);
    status = fvm_worker_run(&config, inspect, &input, test, &worker);
    if (status != FVM_OK)
    {
        fprintf(stderr, "FAIL starting worker: %d\n", status);
        return 0;
    }
    int ok = 1;
    if (test->blocked)
    {
        unsigned i;
        for (i = 0; i < WAIT_ATTEMPTS && !__atomic_load_n(&provider->started, __ATOMIC_ACQUIRE); ++i)
        {
            nanosleep(&delay, NULL);
        }
        ok = i < WAIT_ATTEMPTS;
        status = fvm_worker_stop(worker);
        ok = ok && status == FVM_OK;
    }
    status = fvm_worker_join(worker, &output);
    fvm_worker_destroy(worker);
    if (test->blocked)
    {
        unsigned i;
        for (i = 0; i < WAIT_ATTEMPTS && !__atomic_load_n(&provider->flushed, __ATOMIC_ACQUIRE); ++i)
        {
            nanosleep(&delay, NULL);
        }
        if (!ok || status != FVM_ERROR || i == WAIT_ATTEMPTS)
        {
            fprintf(stderr, "FAIL stop %d status %d flush %u\n", ok, status, i);
        }
        return ok && status == FVM_ERROR && i < WAIT_ATTEMPTS;
    }
    if (status != FVM_OK || output.type != FVM_VALUE_BOOLEAN || !output.boolean)
    {
        fprintf(stderr, "FAIL worker status %d type %d\n", status, output.type);
    }
    return status == FVM_OK && output.type == FVM_VALUE_BOOLEAN && output.boolean;
}


/* EN: Create one conflicting local byte in the private fixture directory.
 * RU: Создать один конфликтующий локальный байт в отдельном каталоге проверки. */
static int local_byte(const char *path, unsigned char byte)
{
    FILE *file = fopen(path, "wb");
    if (!file)
    {
        return 0;
    }
    const int written = fputc(byte, file) == byte;
    const int closed = fclose(file) == 0;
    return written && closed;
}


/* EN: Check file routing, cancellation and reconnection-free reuse with one mounted provider.
 * RU: Проверить маршрутизацию, отмену и повторное использование одного подключения. */
int main(void)
{
    char directory[] = "/tmp/fvm-worker-files-XXXXXX";
    const int cwd = open(".", O_RDONLY);
    if (cwd < 0 || !mkdtemp(directory) || chdir(directory))
    {
        if (cwd >= 0)
        {
            close(cwd);
        }
        return 1;
    }
    MovieAssets assets = {0};
    Provider provider = {0};
    provider.value = 42;
    provider.data.provider = &provider;
    provider.pending.provider = &provider;
    provider.pending.blocked = 1;
    int ok = local_byte("value", 7) && local_byte("local-only", 13) &&
        test_movie_assets_mount_deferred(&assets, &tree, &provider, 4096, defer_node, 0);
    if (!ok)
    {
        fputs("FAIL provider mount\n", stderr);
    }
    WorkerCase test = {0};
    test.routes.spec.session = assets.client;
    test.routes.spec.mode = FVM_EXECUTION_INTERPRETER;
    if (ok)
    {
        ok = run(&test, &provider);
        /* EN/RU: Another native owner may retain the channel after join / канал может
         * удерживаться другим нативным владельцем после join. */
        unsigned char byte = 0;
        size_t used = 0;
        if (ok && (!test.retained || fvm_channel_file_read(test.retained, &byte, 1, &used) == FVM_OK || used))
        {
            fputs("FAIL retired worker fid remains readable\n", stderr);
            ok = 0;
        }
        fvm_channel_release(test.retained);
        test.retained = NULL;
        test.blocked = 1;
        ok = ok && run(&test, &provider);
        /* EN/RU: Cancellation must leave the session usable / отмена не ломает сессию. */
        StyxRpcFileInfo info;
        ok = ok && styxrpc_vfs_stat(assets.client, "value", &info) == STYXRPC_IO_OK && info.length == 1;

        if (!ok)
        {
            fputs("FAIL restored session stat\n", stderr);
        }
    }
    test_movie_assets_stop(&assets);
    FILE *local = fopen("value", "rb");
    int native_byte = local ? fgetc(local) : -1;
    ok = ok && provider.value == 91 && native_byte == 7;
    if (local)
    {
        fclose(local);
    }
    unlink("value");
    unlink("local-only");
    const int restored = fchdir(cwd) == 0;
    close(cwd);
    ok = ok && restored;
    rmdir(directory);
    if (!ok)
    {
        fputs("FAIL paired worker root route or cancelled file read\n", stderr);
        return 1;
    }
    puts("PASS paired worker fs, file Channel, conflict, retired fid, cancellation and session reuse");
    return 0;
}
