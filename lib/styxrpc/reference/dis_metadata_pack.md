# styxrpc_dis_metadata_pack

[Русский](dis_metadata_pack.ru.md) · [Declaration](../include/styxrpc/dis_interface.h#L87) · [Implementation](../protocol/dis_metadata.c#L41) · [Format](../DIS_INTERFACE.md)

```c
#include <styxrpc/dis_interface.h>
#include <stdlib.h>

int styxrpc_dis_metadata_pack(StyxRpcDisBytes fields, StyxRpcDisBytes info,
    StyxRpcDisBytes *out);
```

Link `StyxRpc::rpc`.

## Parameters

Pass optional checked field-name bytes in `fields` (up to 32768 bytes) and optional raw public description in `info` (up to 262144 bytes). At least one slice must be nonempty. Supply a writable `out`. Both inputs stay caller-owned. The codec writes two expanded lengths and one zlib stream.

## Result and lifetime

Returns 1 and owned packed bytes on success, or 0 without touching `out` if the lengths, pointers, allocations or compression fail. Release the returned buffer with `free`. The writer of the complete image appends the stored size and footer. This routine compresses and checks framing. Content validation belongs to the producers and decoders. It performs no I/O.

## Example

```c
StyxRpcDisBytes packed = {0};
if (styxrpc_dis_metadata_pack(fields, description, &packed))
{
    /* Store packed followed by its length and the footer. */
    free((void *)packed.data);
}
```

[See also](dis_metadata_unpack.md) · [Runnable example](../examples/disvm/embedded-interface/README.md)
