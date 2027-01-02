/* Copyright (c) 2027 bhgv
 * EN: Verify that only outstanding work owns a future deadline.
 * RU: Проверить сроки только для незавершённых операций.
 */
#include "../src/message_lanes_internal.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "deadline line %d\n", __LINE__); return 1; } } while (0)

/* EN: Accept unused test delivery. / RU: Принять неиспользуемую тестовую доставку. */
static int receive(void *state, uint32_t tag, uint64_t ordinal, const void *bytes, size_t size)
{
    (void)state; (void)tag; (void)ordinal; (void)bytes; (void)size;
    return 1;
}

int main(void)
{
    const unsigned char key[STYXRPC_BULK_TCP_KEY_BYTES] = {0};
    const uint32_t tag = 1;
    const StyxRpcMessageLanesConfig config = {
        .listen_address = "127.0.0.1", .peer_address = "127.0.0.1",
        .session_key = key, .tags = &tag, .tag_count = 1,
        .queue_bytes = 4096, .batch_bytes = 4096, .batch_records = 8,
        .reorder_window = 8, .high_age_ms = 20, .high_rtt_ms = 30,
        .probe_interval_ms = 250, .retry_ms = 500, .io_buffer_bytes = 256,
        .idle_ms = 3000, .recv = receive
    };
    StyxRpcMessageLanes *lanes = styxrpc_message_lanes_create(&config);
    const unsigned char payload[] = {7};
    CHECK(lanes);
    for (uint64_t t = 0; t < 100000; t += 20)
        CHECK(styxrpc_message_lanes_next_delay(lanes, t) == -1);
    lanes->probe_next = 500;
    CHECK(styxrpc_message_lanes_send(lanes, tag, payload, sizeof(payload), 100) == STYXRPC_OK);
    CHECK(styxrpc_message_lanes_next_delay(lanes, 103) == 17);
    /* EN/RU: Expired age is not a periodic retry. / Истёкший возраст не повторяется. */
    CHECK(styxrpc_message_lanes_next_delay(lanes, 120) == 380);
    lanes->tags[0].retry_after = 200;
    CHECK(styxrpc_message_lanes_next_delay(lanes, 120) == 80);
    lanes->probe_next = 0;
    CHECK(styxrpc_message_lanes_next_delay(lanes, 200) == -1);
    /* EN/RU: Outstanding invite and probe each own a finite deadline. / Срок приглашения и замера. */
    lanes->tx[0].id = 2;
    lanes->tx[0].offered_ms = 300;
    lanes->probing = 1;
    lanes->probe_since = 250;
    CHECK(styxrpc_message_lanes_next_delay(lanes, 300) == 2950);
    CHECK(styxrpc_message_lanes_next_delay(lanes, 3250) == 50);
    CHECK(styxrpc_message_lanes_next_delay(lanes, 3300) == -1);
    lanes->probing = 0;
    lanes->tx[0].reply = LANE_READY;
    CHECK(styxrpc_message_lanes_next_delay(lanes, 3300) == -1);
    lanes->probe_next = UINT64_MAX;
    CHECK(styxrpc_message_lanes_next_delay(lanes, 3300) == INT_MAX);
    lanes->tx[0].reply = 0;
    lanes->tx[0].offered_ms = UINT64_MAX - 100;
    CHECK(styxrpc_message_lanes_next_delay(lanes, UINT64_MAX - 7) == 7);
    CHECK(styxrpc_message_lanes_next_delay(lanes, UINT64_MAX) == -1);
    styxrpc_message_lanes_close(lanes);
    puts("PASS idle and finite adaptive deadlines");
    return 0;
}
