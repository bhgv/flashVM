# styxrpc_exchange_recv

[Русский](exchange_recv.ru.md) · [Header](../include/styxrpc/exchange.h) · [Implementation](../src/exchange.c) · [Guide](exchange.md)

```c
#include <styxrpc/exchange.h>
StyxRpcStatus styxrpc_exchange_recv(StyxRpcExchange *exchange, StyxRpcExchangeView view,
    StyxRpcExchangeKind *kind, void *bytes, size_t capacity, size_t *size);
```

Call on the owner to pop the oldest message into the caller’s buffer of
`capacity` bytes. `STYXRPC_EXCHANGE_TYPED` gives known scalars their native
SDK payload and kind. `STYXRPC_EXCHANGE_WIRE` sets `kind` to
`STYXRPC_EXCHANGE_RECORD` and gives the exact full message. For a legacy scalar
the exchange constructs a canonical full record.

`STYXRPC_OK` writes the kind and size and consumes one entry.
`STYXRPC_MORE` means the queue is empty. A bad view, invalid output parameters
or insufficient capacity return `STYXRPC_INVALID` and leave the queued
record and output intact. The copy remains owned by the caller. The call
performs no wire I/O.
