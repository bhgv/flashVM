# styxrpc_named_cell_ref_read

[Русский](named_cell_ref_read.ru.md) · [Declaration](../include/styxrpc/named_cell.h#L62) · [Implementation](../src/named_cell_wire.c#L240)

Accept either a root descriptor or a path with decimal coercion.
The last key must end at the frame boundary.

Use the typed codec to preserve distinct numeric and string keys. [`styxrpc_named_cell_path_read`](named_cell_path_read.md)

```c
#include <styxrpc/named_cell.h>

int styxrpc_named_cell_ref_read(const void *frame, size_t size,
    StyxRpcNamedField *keys, size_t capacity, size_t *count);
```

| Argument | Meaning |
| --- | --- |
| `frame` | Borrowed tag-8 frame. Its token occupies bytes 1 through 24. |
| `size` | Frame length including the tag, at most 65,536 bytes. |
| `keys` | Output array for borrowed key spans. NULL validates without returning spans. |
| `capacity` | Count of available entries in keys. Ignored if keys is NULL. |
| `count` | Required output. Zero for a root, 1 through 32 for a path. |

Returns 1 on success or 0 for invalid arguments, extents or layout.
Failure preserves `keys` and `count`. The spans borrow `frame` and
expire with it. This call validates extents. Token admission and key
meaning are decided separately.

```c
size_t depth;
if (styxrpc_named_cell_ref_read(frame, length, NULL, 0, &depth))
{
    const unsigned char *token = (const unsigned char *)frame + 1;
    /* Attach using token. depth holds the number of path keys. */
}
```

Available in portable `StyxRpc::rpc`. No I/O or allocation. Calls with separate output storage can run concurrently.

[Protocol](named_cell.md) · [Executable check](../tests/named_cell.c)
