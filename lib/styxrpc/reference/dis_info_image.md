# styxrpc_dis_info_image

[Русский](dis_info_image.ru.md) · [Guide](../DIS_INTERFACE.md) · [Declaration](../include/styxrpc/dis_interface.h#L76) · [Implementation](../protocol/dis_interface.c)

```c
#include <styxrpc/dis_interface.h>

int styxrpc_dis_info_image(const void *image, size_t size, StyxRpcDisInfo *out);
```

Link `StyxRpc::rpc`.

## Parameters

`image` is the stable image buffer and `size` its length in bytes. `out` receives borrowed views. The function finds the footer and validates its enclosed metadata. For checking an already extracted block use `styxrpc_dis_info_parse`.

## Result and lifetime

Returns 1 with a description, 0 with no recognized footer (including null or short input), or −1 for a recognized invalid block or a missing `out` when metadata is present. Use outputs only on 1. Instructions and linkage in the image remain for the Dis loader to verify.

This operation uses memory only, with no allocation or I/O. Keep the input stable through the call.

## Example

```c
StyxRpcDisInfo info;
StyxRpcDisSymbol constant;
if (styxrpc_dis_info_image(image, size, &info) == 1 &&
    styxrpc_dis_info_find(&info, "Step", 4, &constant))
{
    /* constant.value is a counted view of the exact text. */
}
```

[See also](dis_info_parse.md) · [Runnable example](../examples/disvm/embedded-interface/README.md)
