# styxrpc_dis_info_parse

[Русский](dis_info_parse.ru.md) · [Guide](../DIS_INTERFACE.md) · [Declaration](../include/styxrpc/dis_interface.h#L75) · [Implementation](../protocol/dis_interface.c#L176)

```c
#include <styxrpc/dis_interface.h>

int styxrpc_dis_info_parse(const void *bytes, size_t size, StyxRpcDisInfo *out);
```

Link `StyxRpc::rpc`.

## Parameters

`bytes` is a complete description block, for example a copy of `.module-info`. Pass its exact byte count as `size` and a writable `out`. The `DISMETA1` footer belongs to the image container and is outside this block.

## Result and lifetime

Returns 1 on success, 0 for invalid arguments or an invalid description. On success `out` has borrowed views of the module name, public source and index cursor. On 0 it stays unchanged.

This operation uses memory only, with no allocation or I/O. Keep the input stable through the call.

## Example

```c
StyxRpcDisInfo info;
if (styxrpc_dis_info_parse(bytes.data, bytes.size, &info))
{
    /* Inspect info before releasing bytes.data. */
}
```

[See also](dis_info_find.md) · [Runnable example](../examples/disvm/embedded-interface/README.md)
