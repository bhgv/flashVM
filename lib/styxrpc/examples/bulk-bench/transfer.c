/* Copyright (c) 2026 bhgv
 * EN: Generate and verify position-dependent bytes without storing a payload.
 * RU: Создавать и проверять байты по их позиции без хранения всей нагрузки.
 */
#define _DEFAULT_SOURCE
#include "transfer.h"
#include <endian.h>
#include <errno.h>
#include <inttypes.h>
#include <openssl/crypto.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/eventfd.h>
#include <sys/stat.h>
#include <unistd.h>


/* EN: Form one little-endian fixture word from the stream ID and byte offset.
 * RU: Сформировать слово в младшем порядке байтов из ID и смещения. */
static uint64_t word(uint64_t id, uint64_t offset)
{
    return htole64(id * UINT64_C(0x9e3779b97f4a7c15) ^ (offset / sizeof(uint64_t)));
}


/* EN: Fill the worker's borrowed buffer at its own cursor, including partial words.
 * RU: Заполнить заимствованный буфер работника с его позиции, включая неполные слова. */
static size_t produce(void *context, void *target, size_t size)
{
    BulkLane *lane = context;
    unsigned char *bytes = target;
    size_t skip = (size_t)(lane->offset % sizeof(uint64_t));
    size_t done = 0;
    if (skip)
    {
        uint64_t value = word(lane->id, lane->offset);
        size_t leading = sizeof(value) - skip;
        done = size < leading ? size : leading;
        memcpy(bytes, (unsigned char *)&value + skip, done);
    }
    while (size - done >= sizeof(uint64_t))
    {
        uint64_t value = word(lane->id, lane->offset + done);
        memcpy(bytes + done, &value, sizeof(value));
        done += sizeof(value);
    }
    if (done < size)
    {
        uint64_t tail = word(lane->id, lane->offset + done);
        memcpy(bytes + done, &tail, size - done);
    }
    lane->offset += size;
    return size;
}


/* EN: Verify arbitrary TLS fragments, including leading and trailing partial words.
 * RU: Проверить произвольную порцию TLS, включая неполные слова на границах. */
static int consume(void *context, const void *source, size_t size)
{
    BulkLane *lane = context;
    const unsigned char *bytes = source;
    size_t skip = (size_t)(lane->offset % sizeof(uint64_t));
    size_t done = 0;
    if (skip)
    {
        uint64_t value = word(lane->id, lane->offset);
        size_t leading = sizeof(value) - skip;
        done = size < leading ? size : leading;
        if (memcmp(bytes, (unsigned char *)&value + skip, done))
        {
            return 0;
        }
    }
    while (size - done >= sizeof(uint64_t))
    {
        uint64_t actual;
        memcpy(&actual, bytes + done, sizeof(actual));
        if (actual != word(lane->id, lane->offset + done))
        {
            return 0;
        }
        done += sizeof(actual);
    }
    if (done < size)
    {
        uint64_t tail = word(lane->id, lane->offset + done);
        if (memcmp(bytes + done, &tail, size - done))
        {
            return 0;
        }
    }
    lane->offset += size;
    return 1;
}


/* EN/RU: See transfer.h. / См. transfer.h. */
void bulk_bench_wake(void *context)
{
    BulkRun *run = context;
    if (run->server_wake)
    {
        styxphywake(run->server_wake);
    }
    else if (run->client_wake >= 0)
    {
        while (eventfd_write(run->client_wake, 1) < 0 && errno == EINTR)
        {
        }
    }
}


/* EN: Notify the owner of the finished lane worker using the borrowed context.
 * RU: Сообщить владельцу о завершении работника через заимствованный контекст. */
static void notify_worker(void *context)
{
    BulkLane *lane = context;
    bulk_bench_wake(lane->run);
}


/* EN: Fill one key at an explicit file offset, skipping interrupted short reads.
 * RU: Прочитать один ключ со своей позиции, повторяя прерванные чтения. */
static int read_key(int fd, off_t offset, unsigned char *key)
{
    size_t used = 0;
    while (used < STYXRPC_BULK_TCP_KEY_BYTES)
    {
        ssize_t got = pread(fd, key + used, STYXRPC_BULK_TCP_KEY_BYTES - used, offset + (off_t)used);
        if (got < 0 && errno == EINTR)
        {
            continue;
        }
        if (got <= 0)
        {
            return 0;
        }
        used += (size_t)got;
    }
    return 1;
}


/* EN/RU: See transfer.h. / См. transfer.h. */
int bulk_bench_prepare(BulkRun *run, size_t count, uint64_t total, size_t buffer,
    int key_fd, const char *address, int sender)
{
    struct stat key_file;
    if (count > SIZE_MAX / sizeof(*run->lanes) || count > SIZE_MAX / STYXRPC_BULK_TCP_KEY_BYTES ||
        fstat(key_fd, &key_file) || !S_ISREG(key_file.st_mode) ||
        (uintmax_t)key_file.st_size != count * STYXRPC_BULK_TCP_KEY_BYTES)
    {
        return 0;
    }
    run->lanes = calloc(count, sizeof(*run->lanes));
    if (!run->lanes)
    {
        return 0;
    }
    run->count = count;
    for (size_t i = 0; i < count; ++i)
    {
        BulkLane *lane = &run->lanes[i];
        lane->run = run;
        lane->id = i + UINT64_C(1);
        lane->length = total / count + (i < total % count ? 1U : 0U);
        unsigned char key[STYXRPC_BULK_TCP_KEY_BYTES];
        if (read_key(key_fd, (off_t)(i * sizeof(key)), key))
        {
            const StyxRpcBulkTcpConfig config = {.id = lane->id, .length = lane->length, .address = address,
                .key = key, .buffer_bytes = buffer, .idle_ms = run->idle_ms, .produce = sender ? produce : NULL,
                .consume = sender ? NULL : consume, .notify = notify_worker, .state = lane};
            lane->end = styxrpc_bulk_tcp_create(&config);
        }
        OPENSSL_cleanse(key, sizeof(key));
        if (!lane->end)
        {
            return 0;
        }
    }
    return 1;
}


/* EN/RU: See transfer.h. / См. transfer.h. */
int bulk_bench_retire(BulkRun *run)
{
    size_t failures = 0;
    for (size_t i = 0; i < run->count; ++i)
    {
        BulkLane *lane = &run->lanes[i];
        styxrpc_bulk_tcp_close(lane->end);
        if (!lane->confirmed || lane->offset != lane->length)
        {
            if (!failures)
            {
                fprintf(stderr, "lane %zu completed %d and processed %" PRIu64 " of %" PRIu64 " bytes\n",
                    i + 1, lane->confirmed, lane->offset, lane->length);
            }
            ++failures;
        }
    }
    free(run->lanes);
    if (failures)
    {
        fprintf(stderr, "%zu of %zu lanes did not complete\n", failures, run->count);
    }
    return run->count && !failures;
}


/* EN/RU: See transfer.h. / См. transfer.h. */
int bulk_bench_recv(StyxRpcMessagePort *port, void *context, const void *payload, size_t bytes)
{
    BulkRun *run = context;
    StyxRpcBulkRecord record;
    if (!styxrpc_bulk_control_read(payload, bytes, &record) || !record.id || record.id > run->count)
    {
        return 0;
    }
    return styxrpc_bulk_tcp_control_recv(port, run->lanes[record.id - 1].end, payload, bytes);
}


/* EN/RU: See transfer.h. / См. transfer.h. */
StyxRpcStatus bulk_bench_step(BulkRun *run)
{
    int pending = 0;
    for (size_t i = 0; i < run->count; ++i)
    {
        BulkLane *lane = &run->lanes[i];
        if (lane->confirmed)
        {
            continue;
        }
        StyxRpcStatus status = styxrpc_bulk_tcp_step(lane->end, run->port);
        if (status != STYXRPC_OK && status != STYXRPC_MORE)
        {
            fprintf(stderr, "lane %zu: bulk control status %d\n", i + 1, status);
            return STYXRPC_INVALID;
        }
        lane->confirmed = status == STYXRPC_OK;
        if (!lane->confirmed)
        {
            pending = 1;
        }
    }
    return pending ? STYXRPC_MORE : STYXRPC_OK;
}
