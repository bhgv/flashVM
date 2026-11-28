# styxrpc_dis_info_image

[Русский](dis_info_image.ru.md) · [Declaration](../include/styxrpc/dis_interface.h#L82) · [Implementation](../protocol/dis_metadata.c#L171) · [Format](../DIS_INTERFACE.md)

```c
#include <styxrpc/dis_interface.h>
#include <stdlib.h>

int styxrpc_dis_info_image(const void *image, size_t size, StyxRpcDisBytes *out);
```

Link `StyxRpc::rpc`.

## Parameters

`image` is the readable image buffer. `size` is the exact byte count. Pass a writable `out`. The trailing section is checked, expanded, and parsed before the copy is published.

## Result and lifetime

Returns 1 with owned bytes for `free`, 0 with an empty view when the public description is absent, or −1 on malformed data, invalid output or allocation failure. Failure leaves `out` unchanged. The caller can release the image after return. The call allocates bounded memory and performs no I/O or execution. Use `styxrpc_dis_info_parse` on the decoded bytes before lookups.

## Example

```c
StyxRpcDisBytes bytes = {0};
StyxRpcDisInfo info;
if (styxrpc_dis_info_image(image, size, &bytes) == 1 &&
    styxrpc_dis_info_parse(bytes.data, bytes.size, &info))
{
    /* Use the borrowed name, declaration and symbol index here. */
}
free((void *)bytes.data);
```

[See also](dis_info_parse.md) · [Runnable example](../examples/disvm/embedded-interface/README.md)
