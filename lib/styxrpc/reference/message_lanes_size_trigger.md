# styxrpc_message_lanes_size_trigger

[Русский](message_lanes_size_trigger.ru.md) · [Adaptive message lanes](../MESSAGE_LANES.md)

Configure the independent byte-pressure scheduling trigger before the first
controller step. It detects a ready prefix of one ordered application tag
whose encoded byte count reaches the threshold, even if the record-count,
age and RTT triggers do not fire. The existing negotiation and workers then
open a separate TCP/TLS lane; independent tags can continue on UniBus.

```c
#include <styxrpc/message_lanes.h>
int styxrpc_message_lanes_size_trigger(StyxRpcMessageLanes *lanes,
                                      size_t high_bytes);
```

Link `StyxRpc::message_lanes`. `lanes` is a live owned controller created
with [message_lanes_create](message_lanes_create.md), not yet bound to a port.
`high_bytes` is the minimum encoded bytes in one eligible prefix, from zero
(disabled, the SDK default) through the configured `batch_bytes`.
Return 1 on success, 0 for an invalid controller, an already bound controller
or a threshold exceeding one batch. Failure leaves configuration unchanged.
Call only on the controller owner thread; no I/O, socket creation, blocking
or allocation occurs in this operation.

```c
/* After create and before driving the port; the batch must allow 8192 bytes. */
if (!styxrpc_message_lanes_size_trigger(lanes, 8192)) {
    /* Reject the invalid configuration. */
}
```

The threshold is a scheduling hint, not a message or file size limit.
The bounded buffers and record framing are independent. If the peer cannot
admit a lane the existing fallback retries on the base port. For large logical
byte payloads with 64-bit lengths, use the existing
[dedicated byte stream](../BULK_CONTROL.md); the message-lane controller
does not implicitly turn an arbitrary huge named Channel value into that stream.

[message_lanes_parallel](message_lanes_parallel.md) ·
[message_lanes_send](message_lanes_send.md) · [message_lanes_step](message_lanes_step.md)
