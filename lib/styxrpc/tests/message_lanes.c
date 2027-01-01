/* Copyright (c) 2026 bhgv
 * EN: Observe adaptive epochs and overtaking on a mounted UniBus port between two native processes.
 * RU: Проверить адаптивные эпохи и обгон записей на порту UniBus между двумя процессами.
 */
#include "message_lanes_fixture.h"
#include "styxrpc/scalar_client.h"
#include "styxrpc/scalar_module.h"
#include "flashvm/sorder.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include <string.h>
#include <time.h>
#include <unistd.h>


/* EN: Read synthetic test admission times from the monotonic clock.
 * RU: Получить монотонное время для событий теста. */
static uint64_t now_ms(void)
{
    struct timespec time;
    return clock_gettime(CLOCK_MONOTONIC, &time) ? 0 :
        AGE_BOUND + 25U + (uint64_t)time.tv_sec * 1000 + (uint64_t)time.tv_nsec / 1000000;
}


/* EN: Derive a reproducible byte from direction, tag, ordinal, and offset.
 * RU: Получить воспроизводимый байт по направлению, тегу, номеру и смещению. */
static unsigned char pattern(int sender, uint32_t tag, uint64_t ordinal, size_t offset)
{
    return (unsigned char)((unsigned)sender * 193U + tag * 53U + ordinal * 11U + offset);
}


/* EN: Check callbacks are contiguous, correctly sourced and exactly once for each tag.
 * RU: Проверить порядок, источник и однократность вызова по каждому тегу. */
static int recv_message(void *opaque, uint32_t tag, uint64_t ordinal, const void *input, size_t size)
{
    Fixture *fixture = opaque;
    uint64_t *next = tag == HEAVY ? &fixture->heavy : &fixture->light;
    const unsigned char *bytes = input;
    if ((tag != HEAVY && tag != LIGHT) || ordinal != *next || size != (fixture->mode == BYTE_PRESSURE && tag == HEAVY && !ordinal ? HEAVY_BODY : BODY))
    {
        return 0;
    }
    for (size_t i = 0; i < size; ++i)
    {
        if (bytes[i] != pattern(!fixture->provider, tag, ordinal, i))
        {
            return 0;
        }
    }
    ++*next;
    if (tag == LIGHT && (fixture->mode == PARALLEL_RUN ? fixture->heavy == 0 :
        fixture->heavy < fixture->light * TOTAL))
    {
        ++fixture->unrelated;
    }
    return 1;
}


/* EN: Enqueue a burst with overtakers, or alternate every record of two full tags.
 * RU: Поставить пакет с обгоняющими записями либо попеременно записи двух тегов. */
static int queue_epoch(Fixture *fixture, unsigned epoch)
{
    uint64_t now = now_ms();
    int multiple = fixture->mode >= PARALLEL_RUN;
    unsigned count = multiple ? 2 * TOTAL : TOTAL + 1;
    for (unsigned i = 0; i < count; ++i)
    {
        unsigned char bytes[HEAVY_BODY];
        uint32_t tag = (multiple ? i % 2 == 0 : i < TOTAL) ? HEAVY : LIGHT;
        uint64_t ordinal = multiple ? epoch * TOTAL + i / 2 : tag == HEAVY ? epoch * TOTAL + i : epoch;
        size_t length = fixture->mode == BYTE_PRESSURE && tag == HEAVY && !ordinal ? HEAVY_BODY : BODY;
        for (size_t j = 0; j < length; ++j)
        {
            bytes[j] = pattern(fixture->provider, tag, ordinal, j);
        }
        uint64_t queued = fixture->mode == AGE_PRESSURE && i < BURST ? now - AGE_BOUND - 1 : now;
        if (styxrpc_message_lanes_send(fixture->lanes, tag, bytes, length, queued) != STYXRPC_OK)
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Observe wire invitations and base packets before the real controller receives them.
 * RU: Проверить предложения и базовые записи перед доставкой контроллеру. */
static int observe_profile(StyxRpcMessagePort *port, void *opaque, const void *input, size_t size)
{
    Fixture *fixture = opaque;
    const unsigned char *bytes = input;
    if (size == 33 && bytes[0] == 2)
    {
        uint64_t id = 0;
        for (size_t i = 1; i < 9; ++i)
        {
            id = (id << 8) | bytes[i];
        }
        if (id <= fixture->epoch || (id & 1U) == (unsigned)fixture->provider)
        {
            return 0;
        }
        fixture->epoch = id;
        ++fixture->invites;
    }
    else if (size == 13 && bytes[0] == 4)
    {
        ++fixture->refusals;
    }
    else if (size == sizeof(fixture->ready) && bytes[0] == 3 && fixture->mode == MISSING_REPLY)
    {
        memcpy(fixture->ready, input, size);
        fixture->late = 1;
        return 1;
    }
    else if (size == 13 && bytes[0] == 5)
    {
        ++fixture->drops;
    }
    else if (size == 13 && bytes[0] == 7 && fixture->mode == RTT_PRESSURE)
    {
        ++fixture->echoes;
        usleep(40000);
    }
    else if (size > 1 && bytes[0] == 1)
    {
        FVM_SOrderedRecord frame;
        size_t used;
        if (fvm_sordered_read(bytes + 1, size - 1, BODY + FVM_SRECORD_INTEGER_MAX, &frame, &used) != FVM_S_OK)
        {
            return 0;
        }
        uint64_t ordinal = ((uint64_t)frame.ordinal.high << 32) | frame.ordinal.low;
        if (frame.record.tag == HEAVY && ordinal > fixture->heavy)
        {
            ++fixture->overtakes;
        }
    }
    return fixture->original[0].recv(port, fixture->original[0].context, input, size);
}


/* EN: Hold each successful case's TCP ACCEPT until a later base record arrives on this process.
 * RU: Удержать TCP ACCEPT до прихода более поздней записи по основному порту. */
static int observe_tcp(StyxRpcMessagePort *port, void *opaque, const void *input, size_t size)
{
    Fixture *fixture = opaque;
    StyxRpcBulkRecord record;
    if (!styxrpc_bulk_control_read(input, size, &record))
    {
        return 0;
    }
    if (record.action == STYXRPC_BULK_ACCEPT)
    {
        ++fixture->live_lanes;
        if (fixture->live_lanes > fixture->peak_lanes)
        {
            fixture->peak_lanes = fixture->live_lanes;
        }
        if (fixture->mode == PARALLEL_RUN && !fixture->stalled)
        {
            fixture->stalled = record.id;
            return 1;
        }
    }
    else if ((record.action == STYXRPC_BULK_DONE || record.action == STYXRPC_BULK_ABORT) &&
        (record.id & 1U) == (unsigned)fixture->provider && fixture->live_lanes)
    {
        --fixture->live_lanes;
    }
    if (record.action == STYXRPC_BULK_ACCEPT && fixture->mode < REFUSAL)
    {
        if (fixture->delayed)
        {
            return 0;
        }
        fixture->delayed = 1;
        memcpy(fixture->accept, input, size);
        return 1;
    }
    if (record.action == STYXRPC_BULK_DONE)
    {
        ++fixture->finishes;
    }
    if (record.action == STYXRPC_BULK_ABORT)
    {
        ++fixture->aborts;
    }
    return fixture->original[1].recv(port, fixture->original[1].context, input, size);
}


/* EN: Observe the peer capacity and forward its advertisement unchanged.
 * RU: Проверить число каналов пары и передать её объявление без изменений. */
static int observe_parallel(StyxRpcMessagePort *port, void *opaque, const void *input, size_t size)
{
    Fixture *fixture = opaque;
    const unsigned char *bytes = input;
    if (size != 4)
    {
        return 0;
    }
    fixture->peer_limit = ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) |
        ((uint32_t)bytes[2] << 8) | bytes[3];
    return fixture->original[2].recv(port, fixture->original[2].context, input, size);
}


/* EN: Capture the opened port and drive its controller on the provider owner.
 * RU: Запомнить порт и обслуживать контроллер в потоке владельца. */
static void opened(StyxRpcMessagePort *port, void *opaque)
{
    Fixture *fixture = opaque;
    fixture->port = port;
}


/* EN: Release delayed TCP acceptance after the other base record arrived, then step.
 * RU: Передать отложенный ACCEPT после записи по базе и обслужить контроллер. */
static int drive(Fixture *fixture)
{
    if (fixture->delayed && fixture->overtakes > fixture->finishes)
    {
        fixture->delayed = 0;
        if (!fixture->original[1].recv(fixture->port, fixture->original[1].context,
            fixture->accept, sizeof(fixture->accept)))
        {
            return 0;
        }
    }
    if (fixture->late)
    {
        fixture->clock_advance = IDLE_MS + 1;
    }
    int good = styxrpc_message_lanes_step(fixture->lanes, fixture->port,
        now_ms() + fixture->clock_advance) != STYXRPC_INVALID;
    if (good && fixture->late)
    {
        fixture->late = 0;
        good = fixture->original[0].recv(fixture->port, fixture->original[0].context,
            fixture->ready, sizeof(fixture->ready));
    }
    return good;
}


/* EN: Count complete iterations after expected callbacks and control outcomes.
 * RU: Подсчитать законченные итерации по обработчикам и итогам управления. */
static uint64_t completed(const Fixture *fixture)
{
    uint64_t count = fixture->heavy / TOTAL;
    uint64_t light = fixture->mode >= PARALLEL_RUN ? fixture->light / TOTAL : fixture->light;
    if (light < count)
    {
        count = light;
    }
    if ((fixture->mode < REFUSAL || fixture->mode == RTT_PRESSURE ||
        fixture->mode >= STAGING_PRESSURE) && fixture->finishes < count)
    {
        count = fixture->finishes;
    }
    uint64_t settled = fixture->aborts ? (fixture->finishes + 1) / 2 : 0;
    if (fixture->mode == PARALLEL_RUN && settled < count)
    {
        count = settled;
    }
    return count;
}


/* EN: Use a scalar call to advance the provider in lockstep and observe progress.
 * RU: Скалярный вызов продвигает владельца сервера и возвращает состояние. */
static int tick(void *opaque, int64_t argument, int64_t *result)
{
    Fixture *fixture = opaque;
    if (((argument == 2 || argument == 4) && !queue_epoch(fixture, argument == 2)) || !drive(fixture))
    {
        fixture->failed = 1;
        return 0;
    }
    *result = argument == 3 ? fixture->peer_limit : (int64_t)completed(fixture);
    return 1;
}


/* EN: Set up a real same-profile port; vary only pressure, receiver budget, or peer key.
 * RU: Настроить настоящий порт. Меняются порог, бюджет приёмника или ключ пары. */
static int prepare(Fixture *fixture, const unsigned char *key,
    StyxRpcMessageType types[PARALLEL_TYPES])
{
    const uint32_t tags[] = {HEAVY, LIGHT};
    StyxRpcMessageLanesConfig config = {
        .listen_address = "127.0.0.1", .peer_address = "127.0.0.1", .session_key = key,
        .side = (unsigned)fixture->provider, .tags = tags, .tag_count = 2,
        .queue_bytes = 32768, .batch_bytes = fixture->mode == REFUSAL && fixture->provider ? 1024 : 16384,
        .batch_records = BURST, .reorder_window = BURST, .high_records = fixture->mode == AGE_PRESSURE ? 0 : BURST,
        .high_age_ms = fixture->mode == AGE_PRESSURE ? AGE_BOUND : 0, .retry_ms = 2000, .io_buffer_bytes = 913,
        .idle_ms = IDLE_MS, .recv = recv_message, .state = fixture};
    if (fixture->mode == NO_PRESSURE || fixture->mode == BYTE_PRESSURE ||
        (fixture->provider && (fixture->mode == REFUSAL || fixture->mode == MISSING_REPLY)))
    {
        config.high_records = 0;
    }
    if (fixture->mode == RTT_PRESSURE)
    {
        config.high_records = 0;
        config.high_rtt_ms = 30;
        config.probe_interval_ms = 500;
        config.batch_records = TOTAL;
    }
    if (fixture->mode == PARALLEL_RUN)
    {
        config.idle_ms = 1500;
        config.retry_ms = 0;
    }
    fixture->lanes = styxrpc_message_lanes_create(&config);
    if (!fixture->lanes ||
        !styxrpc_message_lanes_size_trigger(fixture->lanes, fixture->mode == BYTE_PRESSURE ? HEAVY_BODY : 0) ||
        !styxrpc_message_lanes_types(fixture->lanes, fixture->original, 11, 12))
    {
        return 0;
    }
    types[0] = fixture->original[0];
    types[0].recv = observe_profile;
    types[0].context = fixture;
    types[1] = fixture->original[1];
    types[1].recv = observe_tcp;
    types[1].context = fixture;
    fixture->types_count = STYXRPC_MESSAGE_LANES_TYPES;
    if (fixture->mode >= PARALLEL_RUN && !(fixture->mode == SINGLE_PEER && fixture->provider))
    {
        uint32_t local = fixture->mode == ASYMMETRIC && fixture->provider ? 1 : 2;
        size_t budget = fixture->mode == STAGING_PRESSURE ? 5000 : 32768;
        if (!styxrpc_message_lanes_parallel(fixture->lanes, local, budget, 13, &fixture->original[2]))
        {
            return 0;
        }
        fixture->types_count = PARALLEL_TYPES;
        types[2] = fixture->original[2];
        types[2].recv = observe_parallel;
        types[2].context = fixture;
    }
    return fixture->mode >= PARALLEL_RUN || queue_epoch(fixture, 0);
}


/* EN: Run the provider exclusively on its own process and message owner.
 * RU: Обслуживать провайдера в отдельном процессе и потоке владельца. */
int lanes_test_serve(Fixture *fixture, int fd, const unsigned char *key)
{
    StyxRpcScalarModule module;
    const StyxRpcExport exports[] = {{"tick", STYXRPC_INT_SIGNATURE, tick, fixture}};
    StyxRpcMessageType types[PARALLEL_TYPES];
    if (fd < 0 || !prepare(fixture, key, types) ||
        styxrpc_scalar_module_init(&module, "lanes.dis", exports, 1) != STYXRPC_OK)
    {
        return 0;
    }
    StyxRpcServer *server = styxrpc_server_create(phyposixfd(fd, CAPS), &styxrpc_scalar_module_tree, &module);
    StyxRpcMessageSpec spec = {types, fixture->types_count, opened, NULL, fixture};
    int good = server && styxrpc_messages_publish(server, "lanes", &spec) == STYXRPC_OK;
    if (good)
    {
        while (styxrpc_server_step(server))
        {
        }
    }
    styxrpc_server_destroy(server);
    return good;
}


/* EN: Drive both owners and deliver a batch from the base port to the client.
 * RU: Обслужить обе стороны и передать клиенту порцию основного порта. */
static int cycle(StyxClient *client, Fixture *fixture, int64_t command, int64_t *result)
{
    return drive(fixture) && styxrpc_scalar_invoke(client, "mounted/lanes.dis", "tick",
        STYXRPC_INT_SIGNATURE, command, 1000, result) == STYXRPC_CALL_OK &&
        styxrpc_messages_pump(fixture->port) != STYXRPC_INVALID;
}


/* EN: Drive both owners until the epoch is delivered in each direction.
 * RU: Обслуживать обе стороны до доставки эпохи в обоих направлениях. */
static int pump(StyxClient *client, Fixture *fixture, unsigned expected)
{
    for (unsigned attempt = 0; attempt < 4000; ++attempt)
    {
        int64_t provider;
        if (!cycle(client, fixture, 0, &provider))
        {
            return 0;
        }
        if (provider >= expected && completed(fixture) >= expected)
        {
            return 1;
        }
        usleep(1000);
    }
    return 0;
}


/* EN: Exchange declarations and capacities before sending interleaved parallel test traffic.
 * RU: Обменяться регистрациями и вместимостями до отправки чередующихся записей. */
static int negotiate(StyxClient *client, Fixture *fixture)
{
    int64_t provider = 0;
    for (unsigned step = 0; step < 32; ++step)
    {
        if (!cycle(client, fixture, 3, &provider))
        {
            return 0;
        }
        if (fixture->peer_limit && provider > 0)
        {
            return fixture->peer_limit == (fixture->mode == ASYMMETRIC ? 1U : 2U) && provider == 2;
        }
    }
    return fixture->mode == SINGLE_PEER && !fixture->peer_limit && !provider;
}


/* EN: Mount the client and repeat the epoch on the same connection in the count-pressure case.
 * RU: Смонтировать клиента и повторить эпоху на том же соединении в тесте порога количества. */
int lanes_test_call(Fixture *fixture, int fd, const unsigned char *key)
{
    StyxRpcMessageType types[PARALLEL_TYPES];
    if (fd < 0 || !prepare(fixture, key, types))
    {
        return 0;
    }
    StyxClient *client = styxclientmountfd(fd, 1024, "lanes", "", 2000, 8);
    StyxRpcMessageSpec spec = {types, fixture->types_count, NULL, NULL, NULL};
    int64_t result;
    int good = client && styxrpc_messages_open_at(client, "lanes", &spec, &fixture->port) == STYXRPC_OK;
    if (good && fixture->mode >= PARALLEL_RUN)
    {
        good = negotiate(client, fixture) && queue_epoch(fixture, 0) && cycle(client, fixture, 4, &result);
    }
    good = good && pump(client, fixture, 1);
    if (good && (fixture->mode == COUNT_PRESSURE || fixture->mode == PARALLEL_RUN))
    {
        good = queue_epoch(fixture, 1) && cycle(client, fixture, 2, &result) && pump(client, fixture, 2);
    }
    /* EN/RU: Finish driving acknowledgements already queued by the final receive. / Доставить последние подтверждения. */
    for (unsigned i = 0; good && i < 5; ++i)
    {
        good = cycle(client, fixture, 0, &result);
    }
    styxrpc_messages_close(fixture->port);
    styxclientshutdown(client);
    styxclientfree(client);
    return good;
}
