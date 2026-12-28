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
    if ((tag != HEAVY && tag != LIGHT) || ordinal != *next || size != BODY)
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
    if (tag == LIGHT && fixture->heavy < fixture->light * TOTAL)
    {
        ++fixture->unrelated;
    }
    return 1;
}


/* EN: Enqueue a burst, two later packets for the same tag and one independent packet.
 * RU: Поставить пакет, две следующие записи того же тега и запись другого тега. */
static int queue_epoch(Fixture *fixture, unsigned epoch)
{
    uint64_t now = now_ms();
    for (unsigned i = 0; i <= TOTAL; ++i)
    {
        unsigned char bytes[BODY];
        uint32_t tag = i < TOTAL ? HEAVY : LIGHT;
        uint64_t ordinal = i < TOTAL ? epoch * TOTAL + i : epoch;
        for (size_t j = 0; j < sizeof(bytes); ++j)
        {
            bytes[j] = pattern(fixture->provider, tag, ordinal, j);
        }
        uint64_t queued = fixture->mode == AGE_PRESSURE && i < BURST ? now - AGE_BOUND - 1 : now;
        if (styxrpc_message_lanes_send(fixture->lanes, tag, bytes, sizeof(bytes), queued) != STYXRPC_OK)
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


/* EN: Use a scalar call to advance the provider in deterministic lockstep and observe progress.
 * RU: Скалярный вызов продвигает владельца сервера и возвращает состояние. */
static int tick(void *opaque, int64_t argument, int64_t *result)
{
    Fixture *fixture = opaque;
    if (argument == 2 && !queue_epoch(fixture, 1))
    {
        return 0;
    }
    if (!drive(fixture))
    {
        fixture->failed = 1;
        return 0;
    }
    uint64_t completed = fixture->heavy / TOTAL;
    if ((fixture->mode < REFUSAL || fixture->mode == RTT_PRESSURE) && fixture->finishes < completed)
    {
        completed = fixture->finishes;
    }
    *result = (int64_t)completed;
    return 1;
}


/* EN: Set up a real same-profile port; vary only pressure, receiver budget, or peer key.
 * RU: Настроить настоящий порт. Меняются порог, бюджет приёмника или ключ пары. */
static int prepare(Fixture *fixture, const unsigned char *key,
    StyxRpcMessageType types[STYXRPC_MESSAGE_LANES_TYPES])
{
    const uint32_t tags[] = {HEAVY, LIGHT};
    StyxRpcMessageLanesConfig config = {
        .listen_address = "127.0.0.1", .peer_address = "127.0.0.1", .session_key = key,
        .side = (unsigned)fixture->provider, .tags = tags, .tag_count = 2,
        .queue_bytes = 32768, .batch_bytes = fixture->mode == REFUSAL && fixture->provider ? 1024 : 16384,
        .batch_records = BURST, .reorder_window = BURST, .high_records = fixture->mode == AGE_PRESSURE ? 0 : BURST,
        .high_age_ms = fixture->mode == AGE_PRESSURE ? AGE_BOUND : 0, .retry_ms = 2000, .io_buffer_bytes = 913,
        .idle_ms = IDLE_MS, .recv = recv_message, .state = fixture};
    if (fixture->mode == NO_PRESSURE ||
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
    fixture->lanes = styxrpc_message_lanes_create(&config);
    if (!fixture->lanes || !styxrpc_message_lanes_types(fixture->lanes, fixture->original, 11, 12))
    {
        return 0;
    }
    types[0] = fixture->original[0];
    types[0].recv = observe_profile;
    types[0].context = fixture;
    types[1] = fixture->original[1];
    types[1].recv = observe_tcp;
    types[1].context = fixture;
    return queue_epoch(fixture, 0);
}


/* EN: Run the provider exclusively on its own process and message owner.
 * RU: Обслуживать провайдера в отдельном процессе и потоке владельца. */
int lanes_test_serve(Fixture *fixture, int fd, const unsigned char *key)
{
    StyxRpcScalarModule module;
    const StyxRpcExport exports[] = {{"tick", STYXRPC_INT_SIGNATURE, tick, fixture}};
    StyxRpcMessageType types[STYXRPC_MESSAGE_LANES_TYPES];
    if (fd < 0 || !prepare(fixture, key, types) ||
        styxrpc_scalar_module_init(&module, "lanes.dis", exports, 1) != STYXRPC_OK)
    {
        return 0;
    }
    StyxRpcServer *server = styxrpc_server_create(phyposixfd(fd, CAPS), &styxrpc_scalar_module_tree, &module);
    StyxRpcMessageSpec spec = {types, STYXRPC_MESSAGE_LANES_TYPES, opened, NULL, fixture};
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


/* EN: Drive both owners until the epoch is delivered in each direction and observed on the wire.
 * RU: Обслуживать обе стороны до доставки эпохи в обоих направлениях. */
static int pump(StyxClient *client, Fixture *fixture, unsigned expected)
{
    for (unsigned attempt = 0; attempt < 4000; ++attempt)
    {
        int64_t provider;
        if (!drive(fixture) || styxrpc_scalar_invoke(client, "mounted/lanes.dis", "tick",
             STYXRPC_INT_SIGNATURE, 0, 1000, &provider) != STYXRPC_CALL_OK ||
             styxrpc_messages_pump(fixture->port) == STYXRPC_INVALID)
        {
            return 0;
        }
        if (provider >= expected && fixture->heavy == expected * TOTAL && fixture->light == expected &&
            ((fixture->mode >= REFUSAL && fixture->mode != RTT_PRESSURE) || fixture->finishes == expected))
        {
            return 1;
        }
        usleep(1000);
    }
    return 0;
}


/* EN: Mount the client and repeat the epoch on the same connection in the count-pressure case.
 * RU: Смонтировать клиента и повторить эпоху на том же соединении в тесте порога количества. */
int lanes_test_call(Fixture *fixture, int fd, const unsigned char *key)
{
    StyxRpcMessageType types[STYXRPC_MESSAGE_LANES_TYPES];
    if (fd < 0 || !prepare(fixture, key, types))
    {
        return 0;
    }
    StyxClient *client = styxclientmountfd(fd, 1024, "lanes", "", 2000, 8);
    StyxRpcMessageSpec spec = {types, STYXRPC_MESSAGE_LANES_TYPES, NULL, NULL, NULL};
    int good = client && styxrpc_messages_open_at(client, "lanes", &spec, &fixture->port) == STYXRPC_OK &&
        pump(client, fixture, 1);
    if (good && fixture->mode == COUNT_PRESSURE)
    {
        int64_t echoed;
        good = queue_epoch(fixture, 1) &&
            styxrpc_scalar_invoke(client, "mounted/lanes.dis", "tick", STYXRPC_INT_SIGNATURE, 2, 1000,
                &echoed) == STYXRPC_CALL_OK && pump(client, fixture, 2);
    }
    /* EN/RU: Finish driving acknowledgements already queued by the final receive. / Доставить последние подтверждения. */
    for (unsigned i = 0; good && i < 5; ++i)
    {
        int64_t echoed;
        good = drive(fixture) && styxrpc_scalar_invoke(client, "mounted/lanes.dis", "tick",
            STYXRPC_INT_SIGNATURE, 0, 1000, &echoed) == STYXRPC_CALL_OK &&
            styxrpc_messages_pump(fixture->port) != STYXRPC_INVALID;
    }
    styxrpc_messages_close(fixture->port);
    styxclientshutdown(client);
    styxclientfree(client);
    return good;
}
