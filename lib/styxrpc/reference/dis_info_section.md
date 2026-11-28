# styxrpc_dis_info_section

[Русский](dis_info_section.ru.md) · [Declaration](../include/styxrpc/dis_interface.h#L97) · [Implementation](../protocol/dis_metadata.c#L144) · [Format](../DIS_INTERFACE.md)

```c
#include <styxrpc/dis_interface.h>
#include <stdlib.h>

int styxrpc_dis_info_section(const void *data, size_t size, StyxRpcDisBytes *out);
```

Link `StyxRpc::rpc`.

## Parameters

`data` is the packed block with `size` bytes, excluding its footer. Pass writable `out`. The codec expands the block, checks the description and returns a standalone copy of just the public section.

## Result and lifetime

Returns 1 and owned bytes (or an empty view when the block carries only names), or 0 if the framing, compression or public description is invalid. On failure `out` is unchanged. Release nonempty bytes with `free`. The call does no I/O. Use `styxrpc_dis_info_image` when the input contains the complete image.

## Example

```c
StyxRpcDisBytes bytes;
if (styxrpc_dis_info_section(packed, stored_size, &bytes))
{
    /* Use the optional description through the last borrowed view. */
    free((void *)bytes.data);
}
```

[See also](dis_info_image.md) · [Runnable example](../examples/disvm/embedded-interface/README.md)
