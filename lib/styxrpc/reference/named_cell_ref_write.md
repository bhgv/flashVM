# styxrpc_named_cell_ref_write

[Русский](named_cell_ref_write.ru.md) · [Declaration](../include/styxrpc/named_cell.h#L70) · [Implementation](../src/named_cell_wire.c#L266)

Encode a descriptor from the cell root. Key byte lengths use big-endian
order.

Use the typed codec to preserve distinct numeric and string keys. [`styxrpc_named_cell_path_write`](named_cell_path_write.md)

```c
#include <styxrpc/named_cell.h>

int styxrpc_named_cell_ref_write(const void *token, const StyxRpcNamedField *keys,
    size_t count, void *frame, size_t capacity, size_t *size);
```

| Argument | Meaning |
| --- | --- |
| `token` | Borrowed 24-byte token. |
| `keys` | Borrowed key spans. NULL is allowed with count zero. |
| `count` | 0 for a root reference, 1 through 32 for a path. |
| `frame` | Writable destination disjoint from the inputs. |
| `capacity` | Destination capacity in bytes. |
| `size` | Output byte length of the entire descriptor. |

Returns 1 and writes `frame` and `size`. An invalid argument, count, length
or insufficient capacity returns 0 and preserves both outputs.
The frame limit is 65,536 bytes and a key can contain 0 through 65,535 bytes.
The routine copies the byte spans. A send requires a live token from this
session.

```c
const StyxRpcNamedField keys[] = {{(const unsigned char *)"items", 5},
    {(const unsigned char *)"2", 1}};
unsigned char descriptor[64];
size_t length;
int ok = styxrpc_named_cell_ref_write(token, keys, 2, descriptor, sizeof(descriptor), &length);
```

Available in portable `StyxRpc::rpc`. No I/O or allocation. Calls with separate output storage can run concurrently.

[Protocol](named_cell.md) · [Executable check](../tests/named_cell.c)
