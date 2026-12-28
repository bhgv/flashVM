# `styxrpc_bulk_tcp_control_recv`

[Русский](bulk_tcp_control_recv.ru.md) · [Source](../src/bulk_tcp.c)

```c
#include <styxrpc/bulk_tcp.h>

int styxrpc_bulk_tcp_control_recv(struct StyxRpcMessagePort *port, void *context,
    const void *payload, size_t size);
```

Linux C SDK. Link `StyxRpc::bulk_tcp`.

Apply one control record from the borrowed `port`. Register this function for `STYXRPC_BULK_TCP_TYPE` version `STYXRPC_BULK_TCP_VERSION`, or route by transfer ID to it on the port owner thread. `context` points to the authorized `StyxRpcBulkTcp`. `payload` contains `size` bytes borrowed for the call. The control profile uses exactly `STYXRPC_BULK_CONTROL_BYTES` bytes per record.

Returns one for admitted records, including late records retired with the same exchange, or zero when an argument, profile record or state transition is invalid. Accepted input can queue a response and start a worker. Retire this registration before freeing the endpoint.

[TCP stream setup](../BULK_TCP.md) · [Two-process fixture](../tests/bulk_tcp.c)
