# styxrpc_dis_metadata_unpack

[Русский](dis_metadata_unpack.ru.md) · [Declaration](../include/styxrpc/dis_interface.h#L92) · [Implementation](../protocol/dis_metadata.c#L81) · [Format](../DIS_INTERFACE.md)

```c
#include <styxrpc/dis_interface.h>
#include <stdlib.h>

int styxrpc_dis_metadata_unpack(const void *data, size_t size, StyxRpcDisBytes *out,
    size_t *fields);
```

Link `StyxRpc::rpc`.

## Parameters

`data` and `size` specify the packed block without its image footer. `out` and `fields` are writable outputs. The first two words bound the output before allocation. The function checks the zlib stream's checksum, consumption and exact expanded length.

## Result and lifetime

Returns 1 with one owned buffer and the length of its field-name prefix. The remaining bytes are the public description, if any. On 0 both outputs are unchanged. Release with `free`. Validate each decoded section for its purpose before use. The call consumes bounded memory and uses no I/O.

## Example

```c
StyxRpcDisBytes expanded;
size_t fields_length;
if (styxrpc_dis_metadata_unpack(block, block_size, &expanded, &fields_length))
{
    /* Check the sections before publishing them. */
    free((void *)expanded.data);
}
```

[See also](dis_info_section.md) · [Runnable example](../examples/disvm/embedded-interface/README.md)
