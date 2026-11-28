# styxrpc_module_info_file_until

[Русский](module_info_file_until.ru.md) · [Guide](../DIS_INTERFACE.md) · [Declaration](../include/styxrpc/module_client.h#L140) · [Implementation](../src/image_info.c#L65)

```c
#include <styxrpc/module_client.h>

StyxRpcStatus styxrpc_module_info_file_until(StyxRpcVfsFile *file,
    StyxRpcDisBytes *out, StyxRpcModuleStop stop, void *state);
```

Link `StyxRpc::launch`.

## Parameters

`file` is an opened readable Dis image or raw `.module-info` on the Styx VFS. Keep its bytes and length stable during the call. Pass writable `out`, and the optional cancellation callback `stop` and state as for the directory variant. Reads are positioned from the stat length.

## Result and lifetime

`STYXRPC_OK` returns an owned copy for `free`, or a zero view when the opened file has no recognized description. An invalid or unreadable file, malformed data or allocation failure yields `STYXRPC_INVALID`. An observed stop returns `STYXRPC_CANCELLED`. A failure preserves `out`. The function borrows the file. Retire it after cancellation before attempting further operations.

The call can block on Styx I/O. Keep its session alive through the operation. Include `<stdlib.h>` to release the copy.

## Example

```c
StyxRpcDisBytes bytes = {0};
StyxRpcStatus result = styxrpc_module_info_file_until(file, &bytes, NULL, NULL);
if (result == STYXRPC_OK && bytes.size)
{
    /* Use the owned description bytes. */
}
free((void *)bytes.data);
```

[See also](module_info_at_until.md) · [Runnable example](../examples/disvm/embedded-interface/README.md)
