# `styxrpc_bulk_tcp_step`

[Русский](bulk_tcp_step.ru.md) · [Source](../src/bulk_tcp.c)

```c
#include <styxrpc/bulk_tcp.h>

StyxRpcStatus styxrpc_bulk_tcp_step(StyxRpcBulkTcp *end, struct StyxRpcMessagePort *port);
```

Linux C SDK. Link `StyxRpc::bulk_tcp`.

Advance the exchange for `end` on the owner thread of the borrowed `port`. Both arguments are required. The endpoint stays attached to the same port for its lifetime. A call queues at most one control record and may open a listener or start a data worker. The existing message loop delivers the record. The data worker handles socket I/O and application callbacks independently.

`STYXRPC_MORE` means active or waiting for the queue. Call again after activity or a worker notification. `STYXRPC_OK` means the local control owner reached confirmed completion. `STYXRPC_INVALID` reports a local transfer or control error. `STYXRPC_CANCELLED` reports local cancellation or a peer's ABORT. Keep driving the control port to deliver queued DONE or ABORT even when the local exchange is terminal.

[TCP stream setup](../BULK_TCP.md) · [Two-process fixture](../tests/bulk_tcp.c)
