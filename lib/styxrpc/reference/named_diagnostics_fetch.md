# styxrpc_named_diagnostics_fetch

[Русский](named_diagnostics_fetch.ru.md) · [Declaration](../include/styxrpc/diagnostics.h) · [Client](../src/named_channel_client.c) · [Guide](../DIAGNOSTICS.md)

```c
#include <styxrpc/diagnostics.h>
StyxRpcIoOutcome styxrpc_named_diagnostics_fetch(struct StyxClient *session,
    unsigned char **bytes, size_t *size);
```

Link `StyxRpc::launch`. Pass an attached `session` and writable `bytes` and
`size` outputs. The named provider must enable diagnostics. The call opens
a temporary control fid on `/.channels`, requests a snapshot and closes
the fid. The snapshot does not submit a channel send or recv.

On `STYXRPC_IO_OK`, `bytes` owns a counted UTF-8 line ending in newline
and `size` holds its byte count. Use `free(*bytes)` after reading.
Open failure, refusal or transport loss return the corresponding
`StyxRpcIoOutcome` and preserve both outputs. The call waits for Styx I/O.
Do not invoke it from the owner responsible for serving the same client
connection. Use an independent participant or the local registry API.

```c
unsigned char *report;
size_t length;
if (styxrpc_named_diagnostics_fetch(session, &report, &length) == STYXRPC_IO_OK)
{
    fwrite(report, 1, length, stderr);
    free(report);
}
```

[Local snapshot](named_diagnostics_read.md) · [Runnable C fixture](../tests/flashvm/named_buffer_sdk.c)
