# styxrpc_named_cell_path_read

[Русский](named_cell_path_read.ru.md) · [Declaration](../include/styxrpc/named_cell.h#L44) · [Implementation](../src/named_cell_wire.c#L86)

Read a root descriptor, a path with decimal coercion or a typed path.

```c
#include <styxrpc/named_cell.h>

int styxrpc_named_cell_path_read(const void *frame, size_t size,
    StyxRpcCellPathKey *keys, size_t capacity, size_t *count);
```

| Argument | Meaning |
| --- | --- |
| `frame`, `size` | Borrowed complete tag-8 frame and its length, up to 65,536 bytes. |
| `keys` | Writable array for selectors. Name spans borrow the frame. NULL requests validation and count only. |
| `capacity` | Available entries in `keys`. Ignored if `keys` is NULL. |
| `count` | Required output. Zero for a root, 1–32 for a path. |

Returns 1 on success or 0 for invalid input or insufficient space.
Failure preserves both outputs. The token starts at byte 1.
Index records publish `index`. Name and legacy records publish `name`.
Services check token authority separately. The caller resolves the path
against the current value.

```c
StyxRpcCellPathKey keys[STYXRPC_CELL_PATH_KEYS];
size_t depth;
if (styxrpc_named_cell_path_read(frame, length, keys, STYXRPC_CELL_PATH_KEYS, &depth) &&
    depth && keys[depth - 1].kind == STYXRPC_CELL_PATH_INDEX)
{
    uint32_t index = keys[depth - 1].index; /* Use numeric storage. */
    (void)index;
}
```

Available in portable `StyxRpc::rpc`. No I/O or dynamic allocation.
Calls may run concurrently with independent outputs.

[Write a descriptor](named_cell_path_write.md) · [Protocol](named_cell.md) · [Executable tests](../tests/named_cell.c)
