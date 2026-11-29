# styxrpc_named_cell_path_write

[Русский](named_cell_path_write.ru.md) · [Declaration](../include/styxrpc/named_cell.h#L53) · [Implementation](../src/named_cell_wire.c#L156)

Encode the borrowed token and typed selectors into a named reference.

```c
#include <styxrpc/named_cell.h>

int styxrpc_named_cell_path_write(const void *token, const StyxRpcCellPathKey *keys,
    size_t count, void *frame, size_t capacity, size_t *size);
```

| Argument | Meaning |
| --- | --- |
| `token` | Borrowed 24-byte token. |
| `keys`, `count` | Borrowed selectors, up to 32. Count zero writes a root and permits NULL keys. |
| `frame`, `capacity` | Writable buffer disjoint from inputs and its byte capacity. NULL with zero capacity measures the frame. |
| `size` | Required output for the full descriptor length. |

Returns 1 after encoding or measuring. Invalid arguments, unknown key
kinds, an out-of-range index or insufficient capacity return 0 and
preserve the destination and length. A name may contain 0–65,535
counted bytes within the 65,536-byte full descriptor limit. The service
requires a live token when the descriptor is sent.

```c
const StyxRpcCellPathKey keys[] = {
    {STYXRPC_CELL_PATH_NAME, 0, {(const unsigned char *)"items", 5}},
    {STYXRPC_CELL_PATH_INDEX, 2, {NULL, 0}}
};
unsigned char descriptor[64];
size_t length;
int ok = styxrpc_named_cell_path_write(token, keys, 2,
    descriptor, sizeof(descriptor), &length);
```

Available in portable `StyxRpc::rpc`. No I/O or dynamic allocation.
Calls may run concurrently with independent outputs.

[Read a descriptor](named_cell_path_read.md) · [Protocol](named_cell.md) · [Executable tests](../tests/named_cell.c)
