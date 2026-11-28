# styxrpc_dis_info_tail

[Русский](dis_info_tail.ru.md) · [Guide](../DIS_INTERFACE.md) · [Declaration](../include/styxrpc/dis_interface.h#L64) · [Implementation](../protocol/dis_interface.c)

```c
#include <styxrpc/dis_interface.h>

int styxrpc_dis_info_tail(const void *tail, size_t size, size_t *extent);
```

Link `StyxRpc::rpc`.

## Parameters

`tail` points to at least the final 12 bytes of an image, or to the whole image. `size` is the number of available bytes. On success `extent` receives the number of bytes preceding the footer that belong to the description.

## Result and lifetime

Returns 1 on a recognized footer with a bounded length, 0 if the buffer is absent, too short or unrecognized, and −1 for an invalid recognized length or a missing `extent`. Use the output only on 1. When the input is just a suffix, compare the returned length with the real file length before subtracting offsets.

This operation uses memory only, with no allocation or I/O. Keep the input stable through the call.

## Example

```c
size_t extent;
if (styxrpc_dis_info_tail(last_bytes, 12, &extent) == 1)
{
    /* Check extent against the exact file length. */
}
```

[See also](dis_info_image.md) · [Runnable example](../examples/disvm/embedded-interface/README.md)
