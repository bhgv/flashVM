# Control of dedicated byte streams

**0.3068 checks.** The current SDK test suite verifies 67,108,877 synthetic bytes over three independently checked streams with an active scalar RPC. Each stream exceeds 16 MiB. The optional single-stream count test also completed 4,294,967,313 bytes, a reverse stream and control/error scenarios. These prove the data carrier, not automatic promotion of ordinary named values.

[Русский](BULK_CONTROL.ru.md)

Register `styxrpc.bulk.control` version 1 as a UniBus message type on a
control port. The application associates each exchange with an authorized
source and destination. The transport owner opens one byte stream for the
accepted exchange. Payload flows on that stream, with its own buffers and
worker scheduling. The UniBus records carry the invitation, selection and
completion.

| Record | From | Meaning |
| --- | --- | --- |
| OFFER | Sender | Propose a session-scoped transfer ID, exact byte count and supported carriers. |
| ACCEPT | Receiver | Echo the ID and count, select one offered carrier and announce its endpoint. |
| FINISH | Sender | The data worker sent the exact count and ended its byte stream. |
| DONE | Receiver | The data worker received the exact count and confirmed end of stream. The exchange can close. |
| ABORT | Either peer | Retire the transfer and its private endpoint. |

Use the established peer address with an announced TCP port. For parties that
share a local FIFO registry, ACCEPT can name its local endpoint identity. Keep
an active transfer identity unique across the control port and retire it on
disconnect. End of file and timeouts on the data side reach the transfer's own
worker and cleanup.

The payload is 29 bytes in network byte order. It contains the action (1 byte),
ID (8), byte count (8), supported or selected carrier bits (4) and endpoint
(8). Completion records carry the original byte count with cleared carrier
and endpoint fields. ABORT carries the identity with the other fields cleared.
The byte count is an unsigned 64-bit value and belongs to the data stream.
[Codec and state transitions](include/styxrpc/bulk_control.h)

The C API validates state transitions and queues local records on a registered
UniBus port. It advances locally only after the control queue accepts a record.
Socket or FIFO creation, attachment to the exact authorized peer, worker
cancellation and cleanup on control-port loss are responsibilities of the
transport binding. The hosted [local FIFO binding](BULK_FIFO.md) implements
this lifecycle for endpoints in one process. The test exchanges a 200 GB
offer, acceptance and abort over
an actual UniBus control port. [Test](tests/message_socket.c)

The [TCP/TLS SDK binding](BULK_TCP.md) uses these records under its own
`styxrpc.bulk.tcp.tls` schema and opens a dedicated socket between processes.

Parallel delivery of UniBus messages uses its own per-tag sequence and renewal
barrier. It can reuse [backlog diagnostics](../../disVM/native/terminal/route/PRESSURE.md)
and the [ordered broker](../../disVM/native/terminal/order/broker/README.md).
