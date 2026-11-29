# styxrpc_named_vector_read

[Русский](named_vector_read.ru.md) · [Declaration](../include/styxrpc/named_channel.h#L53) · [Implementation](../src/named_cell_wire.c#L192)

```c
#include <styxrpc/named_channel.h>
int styxrpc_named_vector_read(const void *frame, size_t size,
    StyxRpcNamedField *fields, size_t capacity, size_t *count);
```

StyxRpc::rpc

Read one complete borrowed `frame` of `size` bytes. Provide writable
`fields` with `capacity` positions and a required `count` output. Success
returns 1 and fills the count and item views. Each view borrows bytes from
`frame` until that buffer is freed or overwritten. Invalid framing, pointers
or insufficient positions return 0 and preserve both outputs. The function
allocates no storage, performs no I/O and opens no leases. Attach wanted cells
on independent fids before the next channel operation.

```c
StyxRpcNamedField items[STYXRPC_NAMED_VECTOR_SLOTS];
size_t count;
int ok = styxrpc_named_vector_read(frame, length, items,
    STYXRPC_NAMED_VECTOR_SLOTS, &count);
```

[Protocol](named_channel.md) · [styxrpc_named_vector_write](named_vector_write.md) · [C test](../tests/named_cell.c)
