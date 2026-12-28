# `styxrpc_bulk_tcp_create`

[Русский](bulk_tcp_create.ru.md) · [Source](../src/bulk_tcp.c)

```c
#include <styxrpc/bulk_tcp.h>

StyxRpcBulkTcp *styxrpc_bulk_tcp_create(const StyxRpcBulkTcpConfig *config);
```

Linux C SDK. Link `StyxRpc::bulk_tcp`.

Authorize an endpoint before the peer can offer data. `config` must specify a nonzero session-unique `id`, the exact byte count `length`, and a numeric IPv4 or IPv6 `address`. The producer uses the authorized peer's address. The consumer uses its local bind address. `key` must point to a fresh shared 32-byte key. The function copies the address and key.

Set `buffer_bytes` to a positive worker buffer capacity in bytes and `idle_ms` to a positive connection or I/O inactivity timeout in milliseconds. Supply exactly one of `produce(state, bytes, capacity)` and `consume(state, bytes, size)`. The producer returns a count from 1 through `capacity`, or zero on failure. The consumer accepts all `size` bytes by returning nonzero, or reports failure by returning zero. The optional `notify(state)` runs on the worker after data I/O ends and can wake the port owner. The application owns `state` and keeps it available until close. Callbacks borrow their byte buffer for the duration of the call.

The result is an owned endpoint or `NULL` on invalid arguments or allocation failure. No TCP listener or worker is started by creation.

[TCP stream setup](../BULK_TCP.md) · [Two-process fixture](../tests/bulk_tcp.c)
