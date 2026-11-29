# styxrpc_module_ref_write_bytes_until

[Русский](module_ref_write_bytes_until.ru.md)

[Module references](module_refs.md) · [Declaration](../include/styxrpc/module_ref.h#L65) · [Implementation](../src/variable_ref_client.c#L135)

Link `StyxRpc::launch`.

```c
#include <styxrpc/module_ref.h>

StyxRpcIoOutcome styxrpc_module_ref_write_bytes_until(StyxRpcVfsFile *file, unsigned kind,
    const void *bytes, size_t size, StyxRpcVfsStop stop, void *state);
```


Replace one complete value at offset zero. Use the exact writable
`file` and scalar `kind` obtained through the [reference open](module_ref_open_remote.md).
`bytes` borrows `size` bytes until the call returns. An optional
`stop(state)` is polled during the write.

Malformed values are refused as `STYXRPC_IO_NOT_OPEN` before transmission.
`STYXRPC_IO_OK` confirms the full byte count. A short acknowledgement
is a failed outcome. Cancellation before the write takes effect can
return `STYXRPC_IO_CANCELLED`. A lost acknowledgement can return
`STYXRPC_IO_UNCERTAIN`. Verify the current value before deciding
whether to send again. Serialize operations on the borrowed fid.

```c
const unsigned char nil_string[] = {6, 0, 0};
StyxRpcIoOutcome status = styxrpc_module_ref_write_bytes_until(
    file, STYXRPC_MODULE_REF_STRING, nil_string, sizeof(nil_string), NULL, NULL);
```

[Read value](module_ref_read_bytes_until.md) · [Real socket example](../tests/module_ref_scalar.inc)
