# `styxrpc_message_lanes_create`

[Русский](message_lanes_create.ru.md)

```c
#include <styxrpc/message_lanes.h>

StyxRpcMessageLanes *styxrpc_message_lanes_create(const StyxRpcMessageLanesConfig *config);
```

Linux C SDK. Link `StyxRpc::message_lanes`.

Create an owned controller from `config`, or return `NULL` on invalid settings or allocation failure. Supply numeric IPv4 or IPv6 literals for `listen_address` and `peer_address`, and a fresh shared 32-byte `session_key`. Assign opposite `side` values 0 and 1. `tags` lists `tag_count` distinct nonzero application tags. The controller copies the addresses, key and tags before return.

Set `queue_bytes` to the encoded outbound budget, `batch_bytes` to a positive encoded batch budget at most `queue_bytes`, `batch_records` to the maximum records per batch and `reorder_window` to the maximum forward displacement per incoming tag. Set positive `io_buffer_bytes` and `idle_ms` for the TCP worker and its connection or inactivity deadline. `high_records`, `high_age_ms` and `high_rtt_ms` activate the optional count, wait and round-trip triggers. Zero disables its trigger. Set a positive `probe_interval_ms` when enabling the RTT trigger. `retry_ms` is the pause after a rejected or failed offer and can be zero. All time fields use milliseconds.

`recv(state, tag, ordinal, bytes, size)` is required and runs on the port owner. Return 1 to accept a borrowed payload or 0 to fail the port. It can queue a send on the same controller. The optional `notify(state)` runs on the worker. Use it to signal the owner and return independently of the owner. The application owns `state` until close. Creating a controller allocates local state only. Workers may call the notification concurrently.

[Lane setup](../MESSAGE_LANES.md) · [Two-process fixture](../tests/message_lanes.c) · [Source](../src/message_lanes.c)
