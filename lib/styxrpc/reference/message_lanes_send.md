# `styxrpc_message_lanes_send`

[Русский](message_lanes_send.ru.md)

```c
#include <styxrpc/message_lanes.h>

StyxRpcStatus styxrpc_message_lanes_send(StyxRpcMessageLanes *lanes, uint32_t tag,
    const void *bytes, size_t size, uint64_t now_ms);
```

Linux C SDK. Link `StyxRpc::message_lanes`.

Queue a copy of `size` payload bytes for the configured application `tag` in `lanes`. `bytes` can be `NULL` for an empty record. Use a monotonic millisecond timestamp `now_ms` from the same clock as `step`. Call on the port owner thread, including from the receive callback.

The maximum body size is `STYXRPC_MESSAGE_LANES_PAYLOAD_MAX` bytes before ordered framing.

`OK` means the SDK retained the record and assigned its ordinal. `MORE` means the outbound byte budget is occupied. Retry the same input later. `INVALID` covers malformed arguments, a frame outside local bounds, allocation failure, or a terminal lane controller. On failure or backpressure the input is unchanged and no ordinal is consumed.

[Lane setup](../MESSAGE_LANES.md) · [Two-process fixture](../tests/message_lanes.c) · [Source](../src/message_lanes.c)
