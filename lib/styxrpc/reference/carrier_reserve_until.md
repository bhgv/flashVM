# styxrpc_carrier_reserve_until

[Русский](carrier_reserve_until.ru.md) · [Header](../include/styxrpc/named_srecord.h) · [Implementation](../src/named_channel_client.c) · [Named service](named_channel.md) · `StyxRpc::rpc`

```c
#include <styxrpc/named_srecord.h>
StyxRpcIoOutcome styxrpc_carrier_reserve_until(struct StyxClient *session,
    const void *frame, size_t size, unsigned char token[STYXRPC_CARRIER_TICKET],
    StyxRpcNamedStop stop, void *state);
```

Use a session to the owning registry and a complete record classified as 2 by [styxrpc_named_carrier_class](named_carrier_class.md). The registry copies size bytes and pins its named-cell references. On `STYXRPC_IO_OK` token receives 24 opaque bytes. Send them in a tag 17 record and redeem on the same registry. Release an unused token with [styxrpc_carrier_drop](carrier_drop.md). The call may wait for Styx I/O. An optional stop callback borrows state. Invalid input, a stale reference, a full registry, cancellation or I/O failure leaves token unchanged.
