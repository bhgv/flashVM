# styxrpc_carrier_take_until

[Русский](carrier_take_until.ru.md) · [Header](../include/styxrpc/named_srecord.h) · [Implementation](../src/named_channel_client.c) · [Named service](named_channel.md) · `StyxRpc::rpc`

```c
#include <styxrpc/named_srecord.h>
StyxRpcIoOutcome styxrpc_carrier_take_until(struct StyxClient *session,
    const unsigned char token[STYXRPC_CARRIER_TICKET], unsigned char **bytes,
    size_t *size, StyxRpcVfsFile **lease, StyxRpcNamedStop stop, void *state);
```

Redeem a 24-byte token on a session to its issuer. On `STYXRPC_IO_OK` release bytes with `free` and close the returned lease with `styxrpc_vfs_close`. The buffer holds the original size bytes. Open each independent reference while lease is open. The call may wait for Styx I/O and the optional stop callback borrows state. A failed or cancelled call leaves outputs unchanged. A token that the issuer already claimed cannot be retried.
