# styxrpc_module_info_at_until

[Русский](module_info_at_until.ru.md) · [Guide](../DIS_INTERFACE.md) · [Declaration](../include/styxrpc/module_client.h#L132) · [Implementation](../src/client_exports.inc#L223)

```c
#include <styxrpc/module_client.h>

StyxRpcStatus styxrpc_module_info_at_until(struct StyxFid *directory,
    StyxRpcDisBytes *out, StyxRpcModuleStop stop, void *state);
```

Link `StyxRpc::launch`.

## Parameters

`directory` is the borrowed unopened fid of one published module. Keep it and its live-load request fid valid through the operation. Supply writable `out`. Pass `stop` and its opaque `state` to cancel from the caller thread, or pass `NULL, NULL` to rely on the session's deadlines.

## Result and lifetime

`STYXRPC_OK` returns an owned copy in `out`, or a zero view if the child is unavailable at walk time. Free a nonempty copy with `free((void *)out.data)`. Parsing, I/O or metadata validation failures yield `STYXRPC_INVALID` and an observed stop yields `STYXRPC_CANCELLED`. On failure `out` is unchanged. The temporary metadata fid is retired before return or delegated to the session's deferred cleanup.

The call can block on Styx I/O. Keep its session alive through the operation. Include `<stdlib.h>` to release the copy.

## Example

```c
StyxRpcDisBytes bytes = {0};
StyxRpcDisInfo info;
if (styxrpc_module_info_at_until(directory, &bytes, NULL, NULL) == STYXRPC_OK &&
    styxrpc_dis_info_parse(bytes.data, bytes.size, &info))
{
    /* Use info while bytes.data is alive. */
}
free((void *)bytes.data);
```

[See also](module_info_file_until.md) · [Runnable example](../examples/disvm/embedded-interface/README.md)
