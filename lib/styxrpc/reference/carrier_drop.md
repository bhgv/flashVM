# styxrpc_carrier_drop

[Русский](carrier_drop.ru.md) · [Header](../include/styxrpc/named_srecord.h) · [Implementation](../src/named_channel_client.c) · [Named service](named_channel.md) · `StyxRpc::rpc`

```c
#include <styxrpc/named_srecord.h>
StyxRpcIoOutcome styxrpc_carrier_drop(struct StyxClient *session,
    const unsigned char token[STYXRPC_CARRIER_TICKET]);
```

Discard the caller’s unused 24-byte token on a session to the issuer. The registry frees the stored frame and its lease pins. The caller keeps ownership of the token buffer. The call may wait for Styx I/O. `STYXRPC_IO_OK` means the ticket is retired or was already absent. Other results report a bad session or transport failure.
