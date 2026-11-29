# styxrpc_named_vector_write

[Русский](named_vector_write.ru.md) · [Declaration](../include/styxrpc/named_channel.h#L61) · [Implementation](../src/named_cell_wire.c#L134)

```c
#include <styxrpc/named_channel.h>
int styxrpc_named_vector_write(const StyxRpcNamedField *fields, size_t count,
    void *frame, size_t capacity, size_t *size);
```

StyxRpc::rpc

Read `count` borrowed `fields` and copy their complete frames into a
separate writable `frame` buffer of `capacity` bytes. Success returns 1
and writes the frame length to `size`. Invalid fields or pointers,
insufficient space and protocol limit violations return 0 and preserve
both outputs. The encoder allocates no memory and retains no cells. The
sender keeps its leases until the named channel registry takes the frame.

```c
unsigned char frame[128];
size_t length;
int ok = styxrpc_named_vector_write(items, count, frame, sizeof(frame), &length);
```

[Protocol](named_channel.md) · [styxrpc_named_vector_read](named_vector_read.md) · [C test](../tests/named_cell.c)
